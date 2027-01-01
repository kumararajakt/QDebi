#include "core/DebArchiveReader.h"
#include "core/ControlFileParser.h"

#include <QFileInfo>

#include <archive.h>
#include <archive_entry.h>

#include <algorithm>
#include <array>
#include <memory>
#include <sys/stat.h>

namespace QDebi {

namespace {

struct ArchiveDeleter {
    void operator()(archive *a) const {
        if (a) {
            archive_read_free(a);
        }
    }
};

using ArchivePtr = std::unique_ptr<archive, ArchiveDeleter>;

constexpr qint64 kMaxControlArchiveBytes = 32 * 1024 * 1024;
constexpr qint64 kMaxControlFileBytes = 4 * 1024 * 1024;

QString archiveError(archive *a, const QString &fallback) {
    if (a) {
        const char *err = archive_error_string(a);
        if (err && *err != '\0') {
            return QString::fromUtf8(err);
        }
    }
    return fallback;
}

bool readEntryBytes(archive *a, QByteArray &out, qint64 maxBytes) {
    out.clear();
    std::array<char, 16384> buffer{};
    for (;;) {
        const la_ssize_t n = archive_read_data(a, buffer.data(), buffer.size());
        if (n < 0) {
            return false;
        }
        if (n == 0) {
            break;
        }
        if (out.size() + n > maxBytes) {
            return false;
        }
        out.append(buffer.data(), static_cast<qsizetype>(n));
    }
    return true;
}

QString formatMode(mode_t mode) {
    QString perms(10, QLatin1Char('-'));
    if (S_ISDIR(mode)) perms[0] = QLatin1Char('d');
    else if (S_ISLNK(mode)) perms[0] = QLatin1Char('l');
    else if (S_ISCHR(mode)) perms[0] = QLatin1Char('c');
    else if (S_ISBLK(mode)) perms[0] = QLatin1Char('b');
    else if (S_ISFIFO(mode)) perms[0] = QLatin1Char('p');
    else if (S_ISSOCK(mode)) perms[0] = QLatin1Char('s');

    perms[1] = (mode & S_IRUSR) ? QLatin1Char('r') : QLatin1Char('-');
    perms[2] = (mode & S_IWUSR) ? QLatin1Char('w') : QLatin1Char('-');
    perms[3] = (mode & S_IXUSR) ? ((mode & S_ISUID) ? QLatin1Char('s') : QLatin1Char('x'))
                                : ((mode & S_ISUID) ? QLatin1Char('S') : QLatin1Char('-'));

    perms[4] = (mode & S_IRGRP) ? QLatin1Char('r') : QLatin1Char('-');
    perms[5] = (mode & S_IWGRP) ? QLatin1Char('w') : QLatin1Char('-');
    perms[6] = (mode & S_IXGRP) ? ((mode & S_ISGID) ? QLatin1Char('s') : QLatin1Char('x'))
                                : ((mode & S_ISGID) ? QLatin1Char('S') : QLatin1Char('-'));

    perms[7] = (mode & S_IROTH) ? QLatin1Char('r') : QLatin1Char('-');
    perms[8] = (mode & S_IWOTH) ? QLatin1Char('w') : QLatin1Char('-');
    perms[9] = (mode & S_IXOTH) ? ((mode & S_ISVTX) ? QLatin1Char('t') : QLatin1Char('x'))
                                : ((mode & S_ISVTX) ? QLatin1Char('T') : QLatin1Char('-'));
    return perms;
}

QString normalizeEntryPath(QString rawPath) {
    if (rawPath.startsWith(QStringLiteral("./"))) {
        rawPath.remove(0, 1);
    } else if (!rawPath.startsWith(QLatin1Char('/'))) {
        rawPath.prepend(QLatin1Char('/'));
    }
    if (rawPath == QStringLiteral("/.")) {
        return QStringLiteral("/");
    }
    return rawPath;
}

bool extractControlFile(const QByteArray &controlTarBytes, QByteArray &controlOut, QString &errorOut) {
    ArchivePtr tar(archive_read_new());
    if (!tar) {
        errorOut = QStringLiteral("Failed to allocate libarchive reader for control archive.");
        return false;
    }
    archive_read_support_format_tar(tar.get());
    archive_read_support_filter_all(tar.get());

    if (archive_read_open_memory(tar.get(), controlTarBytes.constData(),
                                 static_cast<size_t>(controlTarBytes.size())) != ARCHIVE_OK) {
        errorOut = QStringLiteral("Failed to open control archive: %1")
                       .arg(archiveError(tar.get(), QStringLiteral("unknown error")));
        return false;
    }

    archive_entry *entry = nullptr;
    while (archive_read_next_header(tar.get(), &entry) == ARCHIVE_OK) {
        const QString name = QString::fromUtf8(archive_entry_pathname(entry));
        if (name == QStringLiteral("./control") || name == QStringLiteral("control")) {
            if (!readEntryBytes(tar.get(), controlOut, kMaxControlFileBytes)) {
                errorOut = QStringLiteral("Failed to read control file from control archive.");
                return false;
            }
            return true;
        }
        archive_read_data_skip(tar.get());
    }

    errorOut = QStringLiteral("Control archive does not contain a 'control' file.");
    return false;
}

struct OuterArchiveStream {
    archive *outer = nullptr;
    std::array<char, 65536> buffer{};
};

la_ssize_t outerStreamRead(archive *, void *clientData, const void **outBuffer) {
    auto *stream = static_cast<OuterArchiveStream *>(clientData);
    const la_ssize_t n = archive_read_data(stream->outer, stream->buffer.data(), stream->buffer.size());
    *outBuffer = stream->buffer.data();
    return n;
}

bool readDataEntries(archive *outerAr, QVector<DebFileEntry> &filesOut, QString &errorOut) {
    ArchivePtr tar(archive_read_new());
    if (!tar) {
        errorOut = QStringLiteral("Failed to allocate libarchive reader for data archive.");
        return false;
    }
    archive_read_support_format_tar(tar.get());
    archive_read_support_filter_all(tar.get());

    OuterArchiveStream stream{outerAr};
    if (archive_read_open(tar.get(), &stream, nullptr, &outerStreamRead, nullptr) != ARCHIVE_OK) {
        errorOut = QStringLiteral("Failed to open data archive: %1")
                       .arg(archiveError(tar.get(), QStringLiteral("unknown error")));
        return false;
    }

    archive_entry *entry = nullptr;
    int rc = ARCHIVE_OK;
    while ((rc = archive_read_next_header(tar.get(), &entry)) == ARCHIVE_OK) {
        const QString path = normalizeEntryPath(QString::fromUtf8(archive_entry_pathname(entry)));
        if (path != QStringLiteral("/")) {
            DebFileEntry item;
            item.path = path;
            item.size = static_cast<qint64>(archive_entry_size(entry));
            const mode_t mode = archive_entry_mode(entry);
            item.permissions = formatMode(mode);
            item.isDirectory = S_ISDIR(mode);
            if (const char *sym = archive_entry_symlink(entry)) {
                item.linkTarget = QString::fromUtf8(sym);
            } else if (const char *hard = archive_entry_hardlink(entry)) {
                item.linkTarget = QString::fromUtf8(hard);
            }
            filesOut.append(std::move(item));
        }
        archive_read_data_skip(tar.get());
    }

    if (rc != ARCHIVE_EOF) {
        errorOut = QStringLiteral("Corrupted data archive: %1")
                       .arg(archiveError(tar.get(), QStringLiteral("read error")));
        return false;
    }

    std::sort(filesOut.begin(), filesOut.end(), [](const DebFileEntry &a, const DebFileEntry &b) {
        return a.path < b.path;
    });
    return true;
}

} // namespace

DebReadResult DebArchiveReader::read(const QString &filePath) {
    DebReadResult result;

    const QFileInfo fi(filePath);
    if (!fi.exists() || !fi.isFile()) {
        result.errorMessage = QStringLiteral("File does not exist: %1").arg(filePath);
        return result;
    }

    ArchivePtr ar(archive_read_new());
    if (!ar) {
        result.errorMessage = QStringLiteral("Failed to initialize libarchive.");
        return result;
    }
    archive_read_support_format_ar(ar.get());

    const QByteArray encodedPath = filePath.toLocal8Bit();
    if (archive_read_open_filename(ar.get(), encodedPath.constData(), 65536) != ARCHIVE_OK) {
        result.errorMessage = QStringLiteral("Not a valid .deb archive: %1")
                                  .arg(archiveError(ar.get(), QStringLiteral("unable to open archive")));
        return result;
    }

    bool hasDebianBinary = false;
    bool hasControl = false;
    bool hasData = false;
    QByteArray controlBytes;
    QVector<DebFileEntry> files;

    archive_entry *entry = nullptr;
    int rc = ARCHIVE_OK;
    while ((rc = archive_read_next_header(ar.get(), &entry)) == ARCHIVE_OK) {
        const QString memberName = QString::fromUtf8(archive_entry_pathname(entry)).trimmed();

        if (memberName == QStringLiteral("debian-binary")) {
            QByteArray verBytes;
            if (!readEntryBytes(ar.get(), verBytes, 1024)) {
                result.errorMessage = QStringLiteral("Failed to read debian-binary header.");
                return result;
            }
            const QString ver = QString::fromUtf8(verBytes).trimmed();
            if (!ver.startsWith(QStringLiteral("2."))) {
                result.errorMessage = QStringLiteral("Unsupported .deb format version: %1").arg(ver);
                return result;
            }
            hasDebianBinary = true;
        } else if (memberName.startsWith(QStringLiteral("control.tar"))) {
            QByteArray controlTarBytes;
            if (!readEntryBytes(ar.get(), controlTarBytes, kMaxControlArchiveBytes)) {
                result.errorMessage = QStringLiteral("Failed to read %1 from .deb archive.").arg(memberName);
                return result;
            }
            if (!extractControlFile(controlTarBytes, controlBytes, result.errorMessage)) {
                return result;
            }
            hasControl = true;
        } else if (memberName.startsWith(QStringLiteral("data.tar"))) {
            if (!readDataEntries(ar.get(), files, result.errorMessage)) {
                return result;
            }
            hasData = true;
        } else {
            archive_read_data_skip(ar.get());
        }
    }

    if (rc != ARCHIVE_EOF) {
        result.errorMessage = QStringLiteral("Corrupted .deb container: %1")
                                  .arg(archiveError(ar.get(), QStringLiteral("read error")));
        return result;
    }

    if (!hasDebianBinary || !hasControl || !hasData) {
        QStringList missing;
        if (!hasDebianBinary) missing << QStringLiteral("debian-binary");
        if (!hasControl) missing << QStringLiteral("control.tar.*");
        if (!hasData) missing << QStringLiteral("data.tar.*");
        result.errorMessage = QStringLiteral("Invalid .deb archive; missing member(s): %1")
                                  .arg(missing.join(QStringLiteral(", ")));
        return result;
    }

    const ControlParseResult parsed = ControlFileParser::parse(controlBytes);
    if (!parsed.success) {
        result.errorMessage = parsed.errorMessage;
        return result;
    }

    result.metadata = parsed.metadata;
    result.metadata.filePath = fi.absoluteFilePath();
    result.metadata.archiveSize = fi.size();
    result.metadata.files = std::move(files);
    result.success = true;
    return result;
}

} // namespace QDebi

#include "core/DebArchiveReader.h"

#include <QTemporaryDir>
#include <QtTest>

#include <archive.h>
#include <archive_entry.h>

#include <cstring>
#include <sys/stat.h>

using namespace QDebi;

namespace {

enum class Compression {
    Gzip,
    Xz
};

QByteArray buildTarArchive(Compression comp, const QVector<QPair<QString, QByteArray>> &files, bool includeDir = true) {
    QByteArray out;
    out.resize(128 * 1024);
    size_t used = 0;

    archive *a = archive_write_new();
    archive_write_set_format_ustar(a);
    if (comp == Compression::Gzip) {
        archive_write_add_filter_gzip(a);
    } else {
        archive_write_add_filter_xz(a);
    }
    archive_write_open_memory(a, out.data(), static_cast<size_t>(out.size()), &used);

    if (includeDir) {
        archive_entry *dir = archive_entry_new();
        archive_entry_set_pathname(dir, "./usr/");
        archive_entry_set_filetype(dir, AE_IFDIR);
        archive_entry_set_perm(dir, 0755);
        archive_write_header(a, dir);
        archive_entry_free(dir);
    }

    for (const auto &pair : files) {
        archive_entry *entry = archive_entry_new();
        const QByteArray nameUtf8 = pair.first.toUtf8();
        archive_entry_set_pathname(entry, nameUtf8.constData());
        archive_entry_set_filetype(entry, AE_IFREG);
        archive_entry_set_perm(entry, 0644);
        archive_entry_set_size(entry, pair.second.size());
        archive_write_header(a, entry);
        archive_write_data(a, pair.second.constData(), static_cast<size_t>(pair.second.size()));
        archive_entry_free(entry);
    }

    archive_write_close(a);
    archive_write_free(a);
    out.resize(static_cast<qsizetype>(used));
    return out;
}

bool writeDebFile(const QString &path,
                  const QByteArray &debianBinary,
                  const QString &controlName,
                  const QByteArray &controlTar,
                  const QString &dataName,
                  const QByteArray &dataTar) {
    archive *ar = archive_write_new();
    archive_write_set_format_ar_bsd(ar);
    const QByteArray pathBytes = path.toLocal8Bit();
    if (archive_write_open_filename(ar, pathBytes.constData()) != ARCHIVE_OK) {
        archive_write_free(ar);
        return false;
    }

    auto addMember = [ar](const QString &name, const QByteArray &bytes) {
        archive_entry *e = archive_entry_new();
        const QByteArray n = name.toUtf8();
        archive_entry_set_pathname(e, n.constData());
        archive_entry_set_filetype(e, AE_IFREG);
        archive_entry_set_perm(e, 0644);
        archive_entry_set_size(e, bytes.size());
        archive_write_header(ar, e);
        archive_write_data(ar, bytes.constData(), static_cast<size_t>(bytes.size()));
        archive_entry_free(e);
    };

    if (!debianBinary.isNull()) {
        addMember(QStringLiteral("debian-binary"), debianBinary);
    }
    if (!controlName.isEmpty()) {
        addMember(controlName, controlTar);
    }
    if (!dataName.isEmpty()) {
        addMember(dataName, dataTar);
    }

    archive_write_close(ar);
    archive_write_free(ar);
    return true;
}

} // namespace

class TestDebArchiveReader : public QObject {
    Q_OBJECT

private slots:
    void readsGzipAndXzDebArchives() {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());

        const QByteArray controlText =
            "Package: qdebi-sample\n"
            "Version: 1.4.2\n"
            "Architecture: all\n"
            "Maintainer: QDebi Team <team@example.org>\n"
            "Installed-Size: 42\n"
            "Depends: bash (>= 5.0)\n"
            "Description: Sample package for testing\n"
            " Long description line.\n";

        const QByteArray controlTar = buildTarArchive(
            Compression::Gzip,
            {{QStringLiteral("./control"), controlText}},
            false);

        const QByteArray dataTar = buildTarArchive(
            Compression::Xz,
            {
                {QStringLiteral("./usr/bin/qdebi-sample"), QByteArray("#!/bin/sh\necho hi\n")},
                {QStringLiteral("./usr/share/doc/qdebi-sample/README"), QByteArray("hello")}
            },
            true);

        const QString debPath = dir.filePath(QStringLiteral("qdebi-sample_1.4.2_all.deb"));
        QVERIFY(writeDebFile(debPath,
                             QByteArray("2.0\n"),
                             QStringLiteral("control.tar.gz"), controlTar,
                             QStringLiteral("data.tar.xz"), dataTar));

        const DebReadResult res = DebArchiveReader::read(debPath);
        QVERIFY2(res.success, qPrintable(res.errorMessage));
        QCOMPARE(res.metadata.packageName, QStringLiteral("qdebi-sample"));
        QCOMPARE(res.metadata.version, QStringLiteral("1.4.2"));
        QCOMPARE(res.metadata.architecture, QStringLiteral("all"));
        QCOMPARE(res.metadata.installedSizeKb, 42);
        QCOMPARE(res.metadata.shortDescription, QStringLiteral("Sample package for testing"));
        QCOMPARE(res.metadata.longDescription, QStringLiteral("Long description line."));
        QCOMPARE(res.metadata.depends, QStringList{QStringLiteral("bash (>= 5.0)")});

        QCOMPARE(res.metadata.files.size(), 3);
        QCOMPARE(res.metadata.files.at(0).path, QStringLiteral("/usr/"));
        QVERIFY(res.metadata.files.at(0).isDirectory);
        QCOMPARE(res.metadata.files.at(1).path, QStringLiteral("/usr/bin/qdebi-sample"));
        QVERIFY(!res.metadata.files.at(1).isDirectory);
        QCOMPARE(res.metadata.files.at(1).size, 18);
        QCOMPARE(res.metadata.files.at(2).path, QStringLiteral("/usr/share/doc/qdebi-sample/README"));
    }

    void rejectsNonExistentAndCorruptFiles() {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());

        const DebReadResult missing = DebArchiveReader::read(dir.filePath(QStringLiteral("nope.deb")));
        QVERIFY(!missing.success);

        const QString garbagePath = dir.filePath(QStringLiteral("garbage.deb"));
        QFile f(garbagePath);
        QVERIFY(f.open(QIODevice::WriteOnly));
        f.write("not an ar archive at all");
        f.close();

        const DebReadResult garbage = DebArchiveReader::read(garbagePath);
        QVERIFY(!garbage.success);
    }

    void rejectsInvalidDebianBinaryVersion() {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());

        const QByteArray controlTar = buildTarArchive(
            Compression::Gzip,
            {{QStringLiteral("control"), QByteArray("Package: x\nVersion: 1\nArchitecture: all\n")}},
            false);
        const QByteArray dataTar = buildTarArchive(Compression::Gzip, {}, true);

        const QString debPath = dir.filePath(QStringLiteral("badver.deb"));
        QVERIFY(writeDebFile(debPath,
                             QByteArray("1.0\n"),
                             QStringLiteral("control.tar.gz"), controlTar,
                             QStringLiteral("data.tar.gz"), dataTar));

        const DebReadResult res = DebArchiveReader::read(debPath);
        QVERIFY(!res.success);
        QVERIFY(res.errorMessage.contains(QStringLiteral("Unsupported .deb format version")));
    }
};

QTEST_MAIN(TestDebArchiveReader)
#include "TestDebArchiveReader.moc"

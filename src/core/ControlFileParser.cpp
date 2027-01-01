#include "core/ControlFileParser.h"

#include <QRegularExpression>

namespace QDebi {

namespace {

QString normalizeLineEndings(QString text) {
    text.replace(QStringLiteral("\r\n"), QStringLiteral("\n"));
    text.replace(QLatin1Char('\r'), QLatin1Char('\n'));
    return text;
}

} // namespace

ControlParseResult ControlFileParser::parse(const QByteArray &rawControl) {
    return parse(QString::fromUtf8(rawControl));
}

ControlParseResult ControlFileParser::parse(const QString &controlText) {
    ControlParseResult result;
    const QString text = normalizeLineEndings(controlText);
    if (text.trimmed().isEmpty()) {
        result.errorMessage = QStringLiteral("Control file is empty.");
        return result;
    }

    QMap<QString, QString> fields;
    QString currentKey;
    QString currentValue;

    const QStringList lines = text.split(QLatin1Char('\n'));
    for (const QString &line : lines) {
        // Stop at blank line separating paragraphs if a second stanza exists.
        if (line.trimmed().isEmpty()) {
            if (!fields.isEmpty() || !currentKey.isEmpty()) {
                break;
            }
            continue;
        }

        if (line.startsWith(QLatin1Char(' ')) || line.startsWith(QLatin1Char('\t'))) {
            if (currentKey.isEmpty()) {
                result.errorMessage = QStringLiteral("Unexpected continuation line before any field header.");
                return result;
            }
            currentValue.append(QLatin1Char('\n'));
            currentValue.append(line);
            continue;
        }

        const qsizetype colonIdx = line.indexOf(QLatin1Char(':'));
        if (colonIdx <= 0) {
            result.errorMessage = QStringLiteral("Malformed control line: %1").arg(line);
            return result;
        }

        if (!currentKey.isEmpty()) {
            fields.insert(currentKey, currentValue.trimmed());
        }

        currentKey = line.left(colonIdx).trimmed().toLower();
        currentValue = line.mid(colonIdx + 1).trimmed();
    }

    if (!currentKey.isEmpty()) {
        fields.insert(currentKey, currentValue.trimmed());
    }

    PackageMetadata &meta = result.metadata;
    meta.rawFields = fields;

    meta.packageName = fields.value(QStringLiteral("package"));
    meta.version = fields.value(QStringLiteral("version"));
    meta.architecture = fields.value(QStringLiteral("architecture"));

    if (meta.packageName.isEmpty() || meta.version.isEmpty() || meta.architecture.isEmpty()) {
        QStringList missing;
        if (meta.packageName.isEmpty()) missing << QStringLiteral("Package");
        if (meta.version.isEmpty()) missing << QStringLiteral("Version");
        if (meta.architecture.isEmpty()) missing << QStringLiteral("Architecture");
        result.errorMessage = QStringLiteral("Control file missing required field(s): %1")
                                  .arg(missing.join(QStringLiteral(", ")));
        return result;
    }

    meta.maintainer = fields.value(QStringLiteral("maintainer"));
    meta.section = fields.value(QStringLiteral("section"));
    meta.priority = fields.value(QStringLiteral("priority"));
    meta.homepage = fields.value(QStringLiteral("homepage"));

    bool okSize = false;
    const qint64 installedKb = fields.value(QStringLiteral("installed-size")).toLongLong(&okSize);
    if (okSize && installedKb >= 0) {
        meta.installedSizeKb = installedKb;
    }

    parseDescription(fields.value(QStringLiteral("description")),
                     meta.shortDescription,
                     meta.longDescription);

    meta.depends = splitDependencyList(fields.value(QStringLiteral("depends")));
    meta.preDepends = splitDependencyList(fields.value(QStringLiteral("pre-depends")));
    meta.recommends = splitDependencyList(fields.value(QStringLiteral("recommends")));
    meta.suggests = splitDependencyList(fields.value(QStringLiteral("suggests")));
    meta.conflicts = splitDependencyList(fields.value(QStringLiteral("conflicts")));
    meta.breaks = splitDependencyList(fields.value(QStringLiteral("breaks")));
    meta.replaces = splitDependencyList(fields.value(QStringLiteral("replaces")));
    meta.provides = splitDependencyList(fields.value(QStringLiteral("provides")));

    result.success = true;
    return result;
}

QStringList ControlFileParser::splitDependencyList(const QString &fieldValue) {
    QStringList items;
    if (fieldValue.trimmed().isEmpty()) {
        return items;
    }

    QString current;
    int parenDepth = 0;

    for (const QChar ch : fieldValue) {
        if (ch == QLatin1Char('(')) {
            ++parenDepth;
            current.append(ch);
        } else if (ch == QLatin1Char(')')) {
            if (parenDepth > 0) --parenDepth;
            current.append(ch);
        } else if (ch == QLatin1Char(',') && parenDepth == 0) {
            const QString trimmed = current.trimmed();
            if (!trimmed.isEmpty()) {
                items.append(trimmed);
            }
            current.clear();
        } else {
            current.append(ch);
        }
    }

    const QString trimmed = current.trimmed();
    if (!trimmed.isEmpty()) {
        items.append(trimmed);
    }

    return items;
}

void ControlFileParser::parseDescription(const QString &rawDescription,
                                         QString &shortOut,
                                         QString &longOut) {
    shortOut.clear();
    longOut.clear();

    if (rawDescription.isEmpty()) {
        return;
    }

    const QStringList lines = rawDescription.split(QLatin1Char('\n'));
    shortOut = lines.first().trimmed();
    if (lines.size() <= 1) {
        return;
    }

    QStringList paragraphs;
    QString currentParagraph;

    for (qsizetype i = 1; i < lines.size(); ++i) {
        QString line = lines.at(i);
        // Strip the single leading space per Debian Policy 5.6.13
        if (line.startsWith(QLatin1Char(' '))) {
            line.remove(0, 1);
        } else if (line.startsWith(QLatin1Char('\t'))) {
            line.remove(0, 1);
        }

        const QString trimmed = line.trimmed();
        if (trimmed == QStringLiteral(".")) {
            if (!currentParagraph.isEmpty()) {
                paragraphs.append(currentParagraph);
                currentParagraph.clear();
            }
            continue;
        }

        // Preserve verbatim indentation (2+ spaces after stripping 1) on its own line.
        if (line.startsWith(QLatin1Char(' '))) {
            if (!currentParagraph.isEmpty()) {
                currentParagraph.append(QLatin1Char('\n'));
            }
            currentParagraph.append(line);
        } else {
            if (!currentParagraph.isEmpty() && !currentParagraph.endsWith(QLatin1Char('\n'))) {
                currentParagraph.append(QLatin1Char(' '));
            }
            currentParagraph.append(trimmed);
        }
    }

    if (!currentParagraph.isEmpty()) {
        paragraphs.append(currentParagraph);
    }

    longOut = paragraphs.join(QStringLiteral("\n\n"));
}

} // namespace QDebi

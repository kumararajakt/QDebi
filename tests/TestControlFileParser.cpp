#include "core/ControlFileParser.h"

#include <QtTest>

using namespace QDebi;

class TestControlFileParser : public QObject {
    Q_OBJECT

private slots:
    void parsesValidControlFile() {
        const QByteArray raw =
            "Package: hello-qdebi\n"
            "Version: 2.12-1ubuntu1\n"
            "Architecture: amd64\n"
            "Maintainer: Jane Doe <jane@example.org>\n"
            "Installed-Size: 1024\n"
            "Section: utils\n"
            "Priority: optional\n"
            "Homepage: https://example.org/hello\n"
            "Depends: libc6 (>= 2.34), libqt6core6t64 (>= 6.5) | libqt6core6, zlib1g\n"
            "Conflicts: hello-old (<< 1.0)\n"
            "Description: Classic greeting utility\n"
            " The GNU hello program produces a familiar, friendly greeting.\n"
            " .\n"
            " Second paragraph with\n"
            " folded continuation line.\n"
            "  verbatim indented line\n";

        const ControlParseResult res = ControlFileParser::parse(raw);
        QVERIFY2(res.success, qPrintable(res.errorMessage));
        QCOMPARE(res.metadata.packageName, QStringLiteral("hello-qdebi"));
        QCOMPARE(res.metadata.version, QStringLiteral("2.12-1ubuntu1"));
        QCOMPARE(res.metadata.architecture, QStringLiteral("amd64"));
        QCOMPARE(res.metadata.maintainer, QStringLiteral("Jane Doe <jane@example.org>"));
        QCOMPARE(res.metadata.installedSizeKb, 1024);
        QCOMPARE(res.metadata.section, QStringLiteral("utils"));
        QCOMPARE(res.metadata.priority, QStringLiteral("optional"));
        QCOMPARE(res.metadata.homepage, QStringLiteral("https://example.org/hello"));
        QCOMPARE(res.metadata.shortDescription, QStringLiteral("Classic greeting utility"));
        QVERIFY(res.metadata.longDescription.contains(QStringLiteral("\n\nSecond paragraph with folded continuation line.")));
        QVERIFY(res.metadata.longDescription.contains(QStringLiteral(" verbatim indented line")));

        QCOMPARE(res.metadata.depends.size(), 3);
        QCOMPARE(res.metadata.depends.at(0), QStringLiteral("libc6 (>= 2.34)"));
        QCOMPARE(res.metadata.depends.at(1), QStringLiteral("libqt6core6t64 (>= 6.5) | libqt6core6"));
        QCOMPARE(res.metadata.depends.at(2), QStringLiteral("zlib1g"));
        QCOMPARE(res.metadata.conflicts, QStringList{QStringLiteral("hello-old (<< 1.0)")});
    }

    void rejectsMissingRequiredFields() {
        const QByteArray missingArch =
            "Package: broken-pkg\n"
            "Version: 1.0\n";

        const ControlParseResult res = ControlFileParser::parse(missingArch);
        QVERIFY(!res.success);
        QVERIFY(res.errorMessage.contains(QStringLiteral("Architecture")));
    }

    void rejectsEmptyAndMalformedInput() {
        QVERIFY(!ControlFileParser::parse(QByteArray("")).success);
        QVERIFY(!ControlFileParser::parse(QByteArray("  leading-continuation\n")).success);
        QVERIFY(!ControlFileParser::parse(QByteArray("NoColonHere\n")).success);
    }

    void splitsDependenciesWithCommasInsideOrWhitespace() {
        const QStringList deps = ControlFileParser::splitDependencyList(
            QStringLiteral("foo (>= 1.0, << 2.0), bar | baz (>= 3.1), qux"));
        QCOMPARE(deps.size(), 3);
        QCOMPARE(deps.at(0), QStringLiteral("foo (>= 1.0, << 2.0)"));
        QCOMPARE(deps.at(1), QStringLiteral("bar | baz (>= 3.1)"));
        QCOMPARE(deps.at(2), QStringLiteral("qux"));
    }
};

QTEST_MAIN(TestControlFileParser)
#include "TestControlFileParser.moc"

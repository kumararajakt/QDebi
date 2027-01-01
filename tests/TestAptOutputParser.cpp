#include "core/AptOutputParser.h"

#include <QtTest>

using namespace QDebi;

class TestAptOutputParser : public QObject {
    Q_OBJECT

private slots:
    void parsesDpkgQueryOutputs() {
        const DpkgQueryStatus installed = AptOutputParser::parseDpkgQueryStatus(
            QStringLiteral("install ok installed\n2.12-1ubuntu1\n"));
        QVERIFY(installed.installed);
        QCOMPARE(installed.version, QStringLiteral("2.12-1ubuntu1"));

        const DpkgQueryStatus configOnly = AptOutputParser::parseDpkgQueryStatus(
            QStringLiteral("deinstall ok config-files\n2.12-1ubuntu1\n"));
        QVERIFY(!configOnly.installed);
        QVERIFY(configOnly.version.isEmpty());

        const DpkgQueryStatus notFound = AptOutputParser::parseDpkgQueryStatus(QString());
        QVERIFY(!notFound.installed);
    }

    void parsesAptSimulateWithChanges() {
        const QString simStdout = QStringLiteral(
            "NOTE: This is only a simulation!\n"
            "Inst libfoo1 (1.2.3-1 Ubuntu:24.04/noble [amd64])\n"
            "Inst libbar2 [2.0-1] (2.1-1 Ubuntu:24.04/noble [amd64])\n"
            "Remv old-conflict [0.9-1]\n"
            "Inst target-pkg (1.0-1 local-deb [amd64])\n");

        const AptSimulateResult res = AptOutputParser::parseAptSimulateOutput(
            simStdout, QString(), 0, QStringLiteral("target-pkg"));

        QVERIFY(res.satisfiable);
        QVERIFY(res.errorLog.isEmpty());
        QCOMPARE(res.changes.size(), 3);

        QCOMPARE(res.changes.at(0).packageName, QStringLiteral("libfoo1"));
        QCOMPARE(res.changes.at(0).version, QStringLiteral("1.2.3-1"));
        QCOMPARE(res.changes.at(0).action, DependencyAction::Install);

        QCOMPARE(res.changes.at(1).packageName, QStringLiteral("libbar2"));
        QCOMPARE(res.changes.at(1).version, QStringLiteral("2.1-1"));
        QCOMPARE(res.changes.at(1).action, DependencyAction::Upgrade);

        QCOMPARE(res.changes.at(2).packageName, QStringLiteral("old-conflict"));
        QCOMPARE(res.changes.at(2).action, DependencyAction::Remove);
    }

    void parsesAptSimulateUnsatisfiable() {
        const QString simStdout = QStringLiteral(
            "The following packages have unmet dependencies:\n"
            " target-pkg : Depends: libmissing (>= 3.0) but it is not installable\n");
        const QString simStderr = QStringLiteral(
            "E: Unable to correct problems, you have held broken packages.\n");

        const AptSimulateResult res = AptOutputParser::parseAptSimulateOutput(
            simStdout, simStderr, 100, QStringLiteral("target-pkg"));

        QVERIFY(!res.satisfiable);
        QCOMPARE(res.changes.size(), 1);
        QCOMPARE(res.changes.at(0).action, DependencyAction::Missing);
        QCOMPARE(res.changes.at(0).packageName, QStringLiteral("libmissing (>= 3.0)"));
        QVERIFY(res.errorLog.contains(QStringLiteral("Unable to correct problems")));
    }

    void parsesAptStatusFdLines() {
        const AptStatusFdEvent pm = AptOutputParser::parseAptStatusFdLine(
            QStringLiteral("pmstatus:hello:45.0000:Unpacking hello (amd64)"));
        QVERIFY(pm.valid);
        QVERIFY(!pm.isError);
        QCOMPARE(pm.progress, 0.45);
        QCOMPARE(pm.message, QStringLiteral("Unpacking hello (amd64)"));

        const AptStatusFdEvent err = AptOutputParser::parseAptStatusFdLine(
            QStringLiteral("pmerror:hello:10.0:Sub-process dpkg returned error"));
        QVERIFY(err.valid);
        QVERIFY(err.isError);

        const AptStatusFdEvent ignore = AptOutputParser::parseAptStatusFdLine(
            QStringLiteral("Selecting previously unselected package hello."));
        QVERIFY(!ignore.valid);
    }
};

QTEST_MAIN(TestAptOutputParser)
#include "TestAptOutputParser.moc"

#include "controller/PackageController.h"
#include "core/MockPackageBackend.h"

#include <QTemporaryDir>
#include <QtTest>

#include <archive.h>
#include <archive_entry.h>

using namespace QDebi;

namespace {

QByteArray makeTarGz(const QString &entryName, const QByteArray &content) {
    QByteArray out(65536, '\0');
    size_t used = 0;
    archive *a = archive_write_new();
    archive_write_set_format_ustar(a);
    archive_write_add_filter_gzip(a);
    archive_write_open_memory(a, out.data(), static_cast<size_t>(out.size()), &used);

    archive_entry *e = archive_entry_new();
    const QByteArray name = entryName.toUtf8();
    archive_entry_set_pathname(e, name.constData());
    archive_entry_set_filetype(e, AE_IFREG);
    archive_entry_set_perm(e, 0644);
    archive_entry_set_size(e, content.size());
    archive_write_header(a, e);
    archive_write_data(a, content.constData(), static_cast<size_t>(content.size()));
    archive_entry_free(e);

    archive_write_close(a);
    archive_write_free(a);
    out.resize(static_cast<qsizetype>(used));
    return out;
}

QString createTestDeb(const QTemporaryDir &dir) {
    const QByteArray controlTar = makeTarGz(
        QStringLiteral("./control"),
        QByteArray("Package: mock-app\nVersion: 1.0.0\nArchitecture: all\nDescription: Mock app\n"));
    const QByteArray dataTar = makeTarGz(
        QStringLiteral("./usr/bin/mock-app"),
        QByteArray("#!/bin/sh\n"));

    const QString debPath = dir.filePath(QStringLiteral("mock-app_1.0.0_all.deb"));
    archive *ar = archive_write_new();
    archive_write_set_format_ar_bsd(ar);
    const QByteArray p = debPath.toLocal8Bit();
    archive_write_open_filename(ar, p.constData());

    auto add = [ar](const char *name, const QByteArray &bytes) {
        archive_entry *e = archive_entry_new();
        archive_entry_set_pathname(e, name);
        archive_entry_set_filetype(e, AE_IFREG);
        archive_entry_set_perm(e, 0644);
        archive_entry_set_size(e, bytes.size());
        archive_write_header(ar, e);
        archive_write_data(ar, bytes.constData(), static_cast<size_t>(bytes.size()));
        archive_entry_free(e);
    };
    add("debian-binary", QByteArray("2.0\n"));
    add("control.tar.gz", controlTar);
    add("data.tar.gz", dataTar);

    archive_write_close(ar);
    archive_write_free(ar);
    return debPath;
}

} // namespace

class TestPackageController : public QObject {
    Q_OBJECT

private slots:
    void installSuccessHidesLogsAndTransitionsToReinstall() {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        const QString debPath = createTestDeb(dir);

        MockPackageBackend backend(MockPackageBackend::Scenario::Install);
        PackageController ctrl(&backend);

        QSignalSpy stateSpy(&ctrl, &PackageController::stateChanged);
        ctrl.openFile(debPath);

        QTRY_COMPARE_WITH_TIMEOUT(ctrl.state(), PackageController::State::Ready, 3000);
        QVERIFY(ctrl.hasPackage());
        QCOMPARE(ctrl.packageName(), QStringLiteral("mock-app"));
        QVERIFY(ctrl.canInstall());
        QVERIFY(!ctrl.canRemove());
        QVERIFY(!ctrl.hasError());
        QVERIFY(ctrl.errorLog().isEmpty());
        QCOMPARE(ctrl.primaryActionLabel(), QStringLiteral("Install Package"));
        QCOMPARE(ctrl.dependencyCount(), 2);

        ctrl.installPackage();
        QCOMPARE(ctrl.state(), PackageController::State::Working);

        // Wait for install + automatic re-check to return to Ready
        QTRY_COMPARE_WITH_TIMEOUT(ctrl.state(), PackageController::State::Ready, 4000);
        QVERIFY(!ctrl.hasError());
        QVERIFY(ctrl.errorLog().isEmpty());
        QVERIFY(ctrl.canRemove());
        QCOMPARE(ctrl.primaryActionLabel(), QStringLiteral("Reinstall Package"));

        // Remove transitions back to NotInstalled without showing error logs
        ctrl.removePackage();
        QTRY_COMPARE_WITH_TIMEOUT(ctrl.state(), PackageController::State::Ready, 4000);
        QVERIFY(!ctrl.hasError());
        QVERIFY(!ctrl.canRemove());
        QCOMPARE(ctrl.primaryActionLabel(), QStringLiteral("Install Package"));
    }

    void failureShowsErrorLogAndCancelDoesNot() {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        const QString debPath = createTestDeb(dir);

        MockPackageBackend backend(MockPackageBackend::Scenario::Fail);
        PackageController ctrl(&backend);

        ctrl.openFile(debPath);
        QTRY_COMPARE_WITH_TIMEOUT(ctrl.state(), PackageController::State::Ready, 3000);

        ctrl.installPackage();
        QTRY_COMPARE_WITH_TIMEOUT(ctrl.state(), PackageController::State::Ready, 4000);
        QVERIFY(ctrl.hasError());
        QVERIFY(!ctrl.errorLog().isEmpty());
        QVERIFY(ctrl.errorLog().contains(QStringLiteral("dpkg: error processing archive")));

        ctrl.dismissError();
        QVERIFY(!ctrl.hasError());

        // Cancel scenario must NOT open error log
        backend.setScenario(MockPackageBackend::Scenario::Cancel);
        ctrl.installPackage();
        QTRY_COMPARE_WITH_TIMEOUT(ctrl.state(), PackageController::State::Ready, 4000);
        QVERIFY(!ctrl.hasError());
        QVERIFY(ctrl.errorLog().isEmpty());
    }
};

QTEST_MAIN(TestPackageController)
#include "TestPackageController.moc"

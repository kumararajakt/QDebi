#include "core/AppInfo.h"

#include <QtTest>

class TestAppInfo : public QObject {
    Q_OBJECT

private slots:
    void metadataIsPopulated() {
        QCOMPARE(QDebi::AppInfo::name(), QStringLiteral("QDebi"));
        QVERIFY(!QDebi::AppInfo::version().isEmpty());
        QVERIFY(!QDebi::AppInfo::description().isEmpty());
        QVERIFY(QDebi::AppInfo::libarchiveVersion().contains(QStringLiteral("libarchive")));
    }
};

QTEST_MAIN(TestAppInfo)
#include "TestAppInfo.moc"

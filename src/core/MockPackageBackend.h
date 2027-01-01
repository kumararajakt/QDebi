#pragma once

#include "core/IPackageBackend.h"

#include <QTimer>

namespace QDebi {

/**
 * @brief Simulated backend for testing and UI previewing on non-Debian hosts.
 */
class MockPackageBackend : public IPackageBackend {
    Q_OBJECT

public:
    enum class Scenario {
        Install,
        Upgrade,
        Reinstall,
        Downgrade,
        MissingDeps,
        Fail,
        Cancel
    };
    Q_ENUM(Scenario)

    explicit MockPackageBackend(Scenario scenario = Scenario::Install, QObject *parent = nullptr);

    bool isAvailable() const override { return true; }
    bool isMock() const override { return true; }

    void setScenario(Scenario scenario);
    Scenario scenario() const { return m_scenario; }
    static Scenario scenarioFromString(const QString &name);

    void checkPackage(const PackageMetadata &meta) override;
    void installPackage(const PackageMetadata &meta, InstallRelation relation) override;
    void removePackage(const QString &packageName) override;
    void cancelCurrentOperation() override;

private:
    void runSimulatedTransaction(bool isRemove);

    Scenario m_scenario = Scenario::Install;
    bool m_installedInSession = false;
    QString m_installedVersion;
    QTimer *m_timer = nullptr;
    int m_step = 0;
    bool m_isRemove = false;
    PackageMetadata m_pendingMeta;
};

} // namespace QDebi

#include "core/MockPackageBackend.h"

namespace QDebi {

MockPackageBackend::MockPackageBackend(Scenario scenario, QObject *parent)
    : IPackageBackend(parent)
    , m_scenario(scenario)
    , m_timer(new QTimer(this)) {
    m_timer->setInterval(250);
    connect(m_timer, &QTimer::timeout, this, [this]() {
        ++m_step;
        if (m_step == 1) {
            emit operationProgress(0.20, m_isRemove ? QStringLiteral("Preparing to remove package...")
                                                    : QStringLiteral("Downloading dependencies..."));
            return;
        }
        if (m_step == 2) {
            emit operationProgress(0.55, m_isRemove ? QStringLiteral("Removing files...")
                                                    : QStringLiteral("Unpacking package..."));
            return;
        }
        if (m_step == 3) {
            if (m_scenario == Scenario::Fail) {
                m_timer->stop();
                OperationResult res;
                res.success = false;
                res.exitCode = 100;
                res.errorSummary = QStringLiteral("Package operation failed (exit code 100).");
                res.fullLog = QStringLiteral(
                    "dpkg: error processing archive %1 (--unpack):\n"
                    " trying to overwrite '/usr/bin/example', which is also in package conflicting-pkg 1.0-1\n"
                    "Errors were encountered while processing:\n"
                    " %1\n"
                    "E: Sub-process /usr/bin/dpkg returned an error code (1)")
                    .arg(m_pendingMeta.filePath.isEmpty() ? QStringLiteral("package.deb") : m_pendingMeta.filePath);
                emit operationFinished(res);
                return;
            }
            if (m_scenario == Scenario::Cancel) {
                m_timer->stop();
                OperationResult res;
                res.success = false;
                res.cancelled = true;
                res.exitCode = 126;
                emit operationFinished(res);
                return;
            }
            emit operationProgress(0.85, QStringLiteral("Configuring package..."));
            return;
        }

        m_timer->stop();
        if (m_isRemove) {
            m_installedInSession = false;
            m_installedVersion.clear();
        } else {
            m_installedInSession = true;
            m_installedVersion = m_pendingMeta.version;
        }

        OperationResult res;
        res.success = true;
        res.exitCode = 0;
        emit operationFinished(res);
    });
}

void MockPackageBackend::setScenario(Scenario scenario) {
    m_scenario = scenario;
    m_installedInSession = false;
    m_installedVersion.clear();
}

MockPackageBackend::Scenario MockPackageBackend::scenarioFromString(const QString &name) {
    const QString lower = name.trimmed().toLower();
    if (lower == QStringLiteral("upgrade")) return Scenario::Upgrade;
    if (lower == QStringLiteral("reinstall")) return Scenario::Reinstall;
    if (lower == QStringLiteral("downgrade")) return Scenario::Downgrade;
    if (lower == QStringLiteral("missing-deps") || lower == QStringLiteral("missing")) return Scenario::MissingDeps;
    if (lower == QStringLiteral("fail")) return Scenario::Fail;
    if (lower == QStringLiteral("cancel")) return Scenario::Cancel;
    return Scenario::Install;
}

void MockPackageBackend::checkPackage(const PackageMetadata &meta) {
    QTimer::singleShot(40, this, [this, meta]() {
        DependencyCheckResult res;
        res.success = true;

        if (m_installedInSession) {
            res.relation = InstallRelation::SameVersion;
            res.installedVersion = m_installedVersion;
            res.satisfiable = true;
            res.summary = QStringLiteral("Same version is already installed.");
            emit checkFinished(res);
            return;
        }

        switch (m_scenario) {
        case Scenario::Install:
        case Scenario::Fail:
        case Scenario::Cancel:
            res.relation = InstallRelation::NotInstalled;
            res.satisfiable = true;
            res.changes = {
                {QStringLiteral("libmock-core1"), QStringLiteral("2.4.0-1"), DependencyAction::Install, QString()},
                {QStringLiteral("mock-common"), QStringLiteral("1.1.0"), DependencyAction::Install, QString()}
            };
            res.summary = QStringLiteral("Requires %1 additional package change(s).").arg(res.changes.size());
            break;
        case Scenario::Upgrade:
            res.relation = InstallRelation::Upgrade;
            res.installedVersion = QStringLiteral("0.9.0-1");
            res.satisfiable = true;
            res.summary = QStringLiteral("All dependencies are satisfied (upgrades from 0.9.0-1).");
            break;
        case Scenario::Reinstall:
            res.relation = InstallRelation::SameVersion;
            res.installedVersion = meta.version;
            res.satisfiable = true;
            res.summary = QStringLiteral("Same version is already installed.");
            break;
        case Scenario::Downgrade:
            res.relation = InstallRelation::Downgrade;
            res.installedVersion = QStringLiteral("99.0.0-1");
            res.satisfiable = true;
            res.summary = QStringLiteral("Newer version (99.0.0-1) is currently installed.");
            break;
        case Scenario::MissingDeps:
            res.relation = InstallRelation::NotInstalled;
            res.satisfiable = false;
            res.changes = {
                {QStringLiteral("libunobtanium1 (>= 4.2)"), QString(), DependencyAction::Missing,
                 QStringLiteral("Depends: libunobtanium1 (>= 4.2) but it is not installable")}
            };
            res.summary = QStringLiteral("Error: Dependency is not satisfiable (libunobtanium1 (>= 4.2)).");
            res.errorLog = QStringLiteral(
                "Some packages could not be installed. This may mean that you have\n"
                "requested an impossible situation.\n\n"
                "The following packages have unmet dependencies:\n"
                " %1 : Depends: libunobtanium1 (>= 4.2) but it is not installable\n"
                "E: Unable to correct problems, you have held broken packages.")
                .arg(meta.packageName);
            break;
        }

        emit checkFinished(res);
    });
}

void MockPackageBackend::installPackage(const PackageMetadata &meta, InstallRelation) {
    m_pendingMeta = meta;
    runSimulatedTransaction(false);
}

void MockPackageBackend::removePackage(const QString &) {
    runSimulatedTransaction(true);
}

void MockPackageBackend::cancelCurrentOperation() {
    if (m_timer->isActive()) {
        m_timer->stop();
        OperationResult res;
        res.success = false;
        res.cancelled = true;
        res.exitCode = 126;
        emit operationFinished(res);
    }
}

void MockPackageBackend::runSimulatedTransaction(bool isRemove) {
    m_timer->stop();
    m_isRemove = isRemove;
    m_step = 0;
    emit operationProgress(-1.0, QStringLiteral("Waiting for authentication..."));
    m_timer->start();
}

} // namespace QDebi

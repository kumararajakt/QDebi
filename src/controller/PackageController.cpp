#include "controller/PackageController.h"
#include "core/DebArchiveReader.h"

#include <QClipboard>
#include <QGuiApplication>
#include <QPointer>
#include <QtConcurrent/QtConcurrentRun>

namespace QDebi {

PackageController::PackageController(IPackageBackend *backend, QObject *parent)
    : QObject(parent)
    , m_backend(backend)
    , m_fileModel(new FileListModel(this))
    , m_fileFilterModel(new FileFilterModel(this))
    , m_dependencyModel(new DependencyModel(this)) {
    m_fileFilterModel->setSourceModel(m_fileModel);

    Q_ASSERT(m_backend != nullptr);
    connect(m_backend, &IPackageBackend::checkFinished,
            this, &PackageController::onCheckFinished);
    connect(m_backend, &IPackageBackend::operationProgress,
            this, &PackageController::onOperationProgress);
    connect(m_backend, &IPackageBackend::operationFinished,
            this, &PackageController::onOperationFinished);
}

bool PackageController::busy() const {
    return m_state == State::Loading ||
           m_state == State::CheckingDeps ||
           m_state == State::Working;
}

bool PackageController::isMockMode() const {
    return m_backend && m_backend->isMock();
}

bool PackageController::backendAvailable() const {
    return m_backend && m_backend->isAvailable();
}

QString PackageController::archiveSizeText() const {
    return m_hasPackage ? FileListModel::formatBytes(m_meta.archiveSize) : QString();
}

QString PackageController::installedSizeText() const {
    if (!m_hasPackage || m_meta.installedSizeKb <= 0) {
        return QStringLiteral("Unknown");
    }
    return FileListModel::formatBytes(m_meta.installedSizeKb * 1024);
}

bool PackageController::canInstall() const {
    if (!m_hasPackage || m_state != State::Ready) {
        return false;
    }
    return backendAvailable() && m_checkResult.success && m_checkResult.satisfiable;
}

bool PackageController::canRemove() const {
    if (!m_hasPackage || m_state != State::Ready) {
        return false;
    }
    return backendAvailable() && (
        m_checkResult.relation == InstallRelation::SameVersion ||
        m_checkResult.relation == InstallRelation::Upgrade ||
        m_checkResult.relation == InstallRelation::Downgrade
    );
}

bool PackageController::needsDowngradeConfirmation() const {
    return m_checkResult.relation == InstallRelation::Downgrade;
}

QString PackageController::primaryActionLabel() const {
    switch (m_checkResult.relation) {
    case InstallRelation::Upgrade:
        return QStringLiteral("Upgrade Package");
    case InstallRelation::SameVersion:
        return QStringLiteral("Reinstall Package");
    case InstallRelation::Downgrade:
        return QStringLiteral("Downgrade Package");
    case InstallRelation::NotInstalled:
    case InstallRelation::Unknown:
    default:
        return QStringLiteral("Install Package");
    }
}

void PackageController::openUrl(const QUrl &url) {
    if (url.isLocalFile()) {
        openFile(url.toLocalFile());
    } else {
        openFile(url.toString());
    }
}

void PackageController::openFile(const QString &pathOrUrl) {
    QString localPath = pathOrUrl.trimmed();
    if (localPath.startsWith(QStringLiteral("file://"))) {
        localPath = QUrl(localPath).toLocalFile();
    }
    if (localPath.isEmpty()) {
        return;
    }

    clearError();
    m_hasPackage = false;
    m_meta = PackageMetadata{};
    m_checkResult = DependencyCheckResult{};
    m_fileModel->clear();
    m_dependencyModel->clear();
    m_statusText = QStringLiteral("Reading package archive...");
    m_statusSeverity = StatusSeverity::Info;

    emit packageChanged();
    emit statusChanged();
    setState(State::Loading);

    QPointer<PackageController> self(this);
    QtConcurrent::run([localPath]() {
        return DebArchiveReader::read(localPath);
    }).then(this, [self](const DebReadResult &res) {
        if (!self) {
            return;
        }
        if (!res.success) {
            self->m_statusText = QStringLiteral("Failed to open .deb package.");
            self->m_statusSeverity = StatusSeverity::Error;
            emit self->statusChanged();
            self->setError(QStringLiteral("Could not open package"), res.errorMessage);
            self->setState(State::LoadError);
            return;
        }

        self->m_meta = res.metadata;
        self->m_hasPackage = true;
        self->m_fileModel->setFiles(self->m_meta.files);
        self->m_fileFilterModel->setFilterText(QString());
        emit self->packageChanged();

        if (!self->backendAvailable()) {
            self->m_statusText = QStringLiteral("APT/dpkg is not available on this system (read-only inspection mode).");
            self->m_statusSeverity = StatusSeverity::Warning;
            emit self->statusChanged();
            self->setState(State::Ready);
            return;
        }

        self->m_statusText = QStringLiteral("Checking dependencies...");
        self->m_statusSeverity = StatusSeverity::Info;
        emit self->statusChanged();
        self->setState(State::CheckingDeps);
        self->m_backend->checkPackage(self->m_meta);
    });
}

void PackageController::installPackage() {
    if (!canInstall()) {
        return;
    }
    clearError();
    m_progress = -1.0;
    m_progressText = QStringLiteral("Starting installation...");
    emit progressChanged();
    setState(State::Working);
    m_backend->installPackage(m_meta, m_checkResult.relation);
}

void PackageController::removePackage() {
    if (!canRemove()) {
        return;
    }
    clearError();
    m_progress = -1.0;
    m_progressText = QStringLiteral("Starting removal...");
    emit progressChanged();
    setState(State::Working);
    m_backend->removePackage(m_meta.packageName);
}

void PackageController::cancelOperation() {
    if (m_state == State::Working) {
        m_backend->cancelCurrentOperation();
    }
}

void PackageController::copyErrorLog() const {
    if (m_errorLog.isEmpty()) {
        return;
    }
    if (QClipboard *cb = QGuiApplication::clipboard()) {
        cb->setText(m_errorLog);
    }
}

void PackageController::dismissError() {
    clearError();
}

void PackageController::setState(State s) {
    if (m_state != s) {
        m_state = s;
        emit stateChanged();
        emit statusChanged();
    }
}

void PackageController::clearError() {
    if (!m_hasError && m_errorSummary.isEmpty() && m_errorLog.isEmpty()) {
        return;
    }
    m_hasError = false;
    m_errorSummary.clear();
    m_errorLog.clear();
    emit errorChanged();
}

void PackageController::setError(const QString &summary, const QString &log) {
    m_hasError = true;
    m_errorSummary = summary;
    m_errorLog = log.isEmpty() ? summary : log;
    emit errorChanged();
}

void PackageController::onCheckFinished(const DependencyCheckResult &res) {
    m_checkResult = res;
    m_dependencyModel->setItems(res.changes);

    if (!res.success || !res.satisfiable) {
        m_statusText = res.summary.isEmpty()
            ? QStringLiteral("Dependencies cannot be satisfied.")
            : res.summary;
        m_statusSeverity = StatusSeverity::Error;
        if (!res.errorLog.isEmpty()) {
            setError(m_statusText, res.errorLog);
        }
    } else if (res.relation == InstallRelation::SameVersion) {
        m_statusText = res.summary.isEmpty()
            ? QStringLiteral("Same version is already installed.")
            : res.summary;
        m_statusSeverity = StatusSeverity::Success;
    } else if (res.relation == InstallRelation::Downgrade) {
        m_statusText = res.summary.isEmpty()
            ? QStringLiteral("A newer version (%1) is already installed.").arg(res.installedVersion)
            : res.summary;
        m_statusSeverity = StatusSeverity::Warning;
    } else {
        m_statusText = res.summary.isEmpty()
            ? QStringLiteral("All dependencies are satisfied.")
            : res.summary;
        m_statusSeverity = res.changes.isEmpty() ? StatusSeverity::Success : StatusSeverity::Info;
    }

    emit statusChanged();
    setState(State::Ready);
}

void PackageController::onOperationProgress(double progress, const QString &text) {
    m_progress = progress;
    m_progressText = text;
    emit progressChanged();
}

void PackageController::onOperationFinished(const OperationResult &res) {
    m_progress = -1.0;
    m_progressText.clear();
    emit progressChanged();

    if (res.cancelled) {
        // Polkit cancellation or user cancel: do NOT show error log.
        clearError();
        m_statusText = QStringLiteral("Operation cancelled.");
        m_statusSeverity = StatusSeverity::Info;
        emit statusChanged();
        setState(State::Ready);
        return;
    }

    if (res.success) {
        // Success: keep logs completely hidden and refresh package state.
        clearError();
        m_statusText = QStringLiteral("Operation completed successfully. Refreshing status...");
        m_statusSeverity = StatusSeverity::Success;
        emit statusChanged();
        setState(State::CheckingDeps);
        m_backend->checkPackage(m_meta);
        return;
    }

    // Failure: reveal error-only log panel with captured stdout/stderr.
    const QString summary = res.errorSummary.isEmpty()
        ? QStringLiteral("Package operation failed (exit code %1).").arg(res.exitCode)
        : res.errorSummary;
    m_statusText = summary;
    m_statusSeverity = StatusSeverity::Error;
    emit statusChanged();
    setError(summary, res.fullLog);
    setState(State::Ready);
}

} // namespace QDebi

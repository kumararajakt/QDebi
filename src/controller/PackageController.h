#pragma once

#include "core/IPackageBackend.h"
#include "core/PackageMetadata.h"
#include "core/PackageStatus.h"
#include "models/DependencyModel.h"
#include "models/FileListModel.h"

#include <QObject>
#include <QUrl>

namespace QDebi {

class PackageController : public QObject {
    Q_OBJECT

    Q_PROPERTY(State state READ state NOTIFY stateChanged)
    Q_PROPERTY(bool busy READ busy NOTIFY stateChanged)
    Q_PROPERTY(bool hasPackage READ hasPackage NOTIFY packageChanged)
    Q_PROPERTY(bool isMockMode READ isMockMode CONSTANT)
    Q_PROPERTY(bool backendAvailable READ backendAvailable CONSTANT)

    // Package metadata
    Q_PROPERTY(QString filePath READ filePath NOTIFY packageChanged)
    Q_PROPERTY(QString packageName READ packageName NOTIFY packageChanged)
    Q_PROPERTY(QString version READ version NOTIFY packageChanged)
    Q_PROPERTY(QString architecture READ architecture NOTIFY packageChanged)
    Q_PROPERTY(QString maintainer READ maintainer NOTIFY packageChanged)
    Q_PROPERTY(QString section READ section NOTIFY packageChanged)
    Q_PROPERTY(QString priority READ priority NOTIFY packageChanged)
    Q_PROPERTY(QString homepage READ homepage NOTIFY packageChanged)
    Q_PROPERTY(QString archiveSizeText READ archiveSizeText NOTIFY packageChanged)
    Q_PROPERTY(QString installedSizeText READ installedSizeText NOTIFY packageChanged)
    Q_PROPERTY(QString shortDescription READ shortDescription NOTIFY packageChanged)
    Q_PROPERTY(QString longDescription READ longDescription NOTIFY packageChanged)
    Q_PROPERTY(QString dependsText READ dependsText NOTIFY packageChanged)
    Q_PROPERTY(QString conflictsText READ conflictsText NOTIFY packageChanged)
    Q_PROPERTY(QString replacesText READ replacesText NOTIFY packageChanged)
    Q_PROPERTY(int fileCount READ fileCount NOTIFY packageChanged)

    // Status & action state
    Q_PROPERTY(QString installedVersion READ installedVersion NOTIFY statusChanged)
    Q_PROPERTY(QString statusText READ statusText NOTIFY statusChanged)
    Q_PROPERTY(StatusSeverity statusSeverity READ statusSeverity NOTIFY statusChanged)
    Q_PROPERTY(bool canInstall READ canInstall NOTIFY statusChanged)
    Q_PROPERTY(bool canRemove READ canRemove NOTIFY statusChanged)
    Q_PROPERTY(bool needsDowngradeConfirmation READ needsDowngradeConfirmation NOTIFY statusChanged)
    Q_PROPERTY(QString primaryActionLabel READ primaryActionLabel NOTIFY statusChanged)
    Q_PROPERTY(int dependencyCount READ dependencyCount NOTIFY statusChanged)
    Q_PROPERTY(bool hasDependencyChanges READ hasDependencyChanges NOTIFY statusChanged)

    // Progress
    Q_PROPERTY(double progress READ progress NOTIFY progressChanged)
    Q_PROPERTY(QString progressText READ progressText NOTIFY progressChanged)

    // Error-only log state (hidden on normal/success)
    Q_PROPERTY(bool hasError READ hasError NOTIFY errorChanged)
    Q_PROPERTY(QString errorSummary READ errorSummary NOTIFY errorChanged)
    Q_PROPERTY(QString errorLog READ errorLog NOTIFY errorChanged)

    // Models
    Q_PROPERTY(QObject *fileModel READ fileModel CONSTANT)
    Q_PROPERTY(QObject *dependencyModel READ dependencyModel CONSTANT)

public:
    enum class State {
        Empty,
        Loading,
        CheckingDeps,
        Ready,
        Working,
        LoadError
    };
    Q_ENUM(State)

    enum class StatusSeverity {
        Info,
        Success,
        Warning,
        Error
    };
    Q_ENUM(StatusSeverity)

    explicit PackageController(IPackageBackend *backend, QObject *parent = nullptr);

    State state() const { return m_state; }
    bool busy() const;
    bool hasPackage() const { return m_hasPackage; }
    bool isMockMode() const;
    bool backendAvailable() const;

    QString filePath() const { return m_meta.filePath; }
    QString packageName() const { return m_meta.packageName; }
    QString version() const { return m_meta.version; }
    QString architecture() const { return m_meta.architecture; }
    QString maintainer() const { return m_meta.maintainer; }
    QString section() const { return m_meta.section; }
    QString priority() const { return m_meta.priority; }
    QString homepage() const { return m_meta.homepage; }
    QString archiveSizeText() const;
    QString installedSizeText() const;
    QString shortDescription() const { return m_meta.shortDescription; }
    QString longDescription() const { return m_meta.longDescription; }
    QString dependsText() const { return m_meta.depends.join(QStringLiteral(", ")); }
    QString conflictsText() const { return m_meta.conflicts.join(QStringLiteral(", ")); }
    QString replacesText() const { return m_meta.replaces.join(QStringLiteral(", ")); }
    int fileCount() const { return static_cast<int>(m_meta.files.size()); }

    QString installedVersion() const { return m_checkResult.installedVersion; }
    QString statusText() const { return m_statusText; }
    StatusSeverity statusSeverity() const { return m_statusSeverity; }
    bool canInstall() const;
    bool canRemove() const;
    bool needsDowngradeConfirmation() const;
    QString primaryActionLabel() const;
    int dependencyCount() const { return m_dependencyModel->rowCount(); }
    bool hasDependencyChanges() const { return m_dependencyModel->rowCount() > 0; }

    double progress() const { return m_progress; }
    QString progressText() const { return m_progressText; }

    bool hasError() const { return m_hasError; }
    QString errorSummary() const { return m_errorSummary; }
    QString errorLog() const { return m_errorLog; }

    QObject *fileModel() const { return m_fileFilterModel; }
    QObject *dependencyModel() const { return m_dependencyModel; }

    Q_INVOKABLE void openFile(const QString &pathOrUrl);
    Q_INVOKABLE void openUrl(const QUrl &url);
    Q_INVOKABLE void installPackage();
    Q_INVOKABLE void removePackage();
    Q_INVOKABLE void cancelOperation();
    Q_INVOKABLE void copyErrorLog() const;
    Q_INVOKABLE void dismissError();

signals:
    void stateChanged();
    void packageChanged();
    void statusChanged();
    void progressChanged();
    void errorChanged();

private:
    void setState(State s);
    void clearError();
    void setError(const QString &summary, const QString &log);
    void onCheckFinished(const DependencyCheckResult &res);
    void onOperationProgress(double progress, const QString &text);
    void onOperationFinished(const OperationResult &res);

    IPackageBackend *m_backend = nullptr;
    FileListModel *m_fileModel = nullptr;
    FileFilterModel *m_fileFilterModel = nullptr;
    DependencyModel *m_dependencyModel = nullptr;

    State m_state = State::Empty;
    bool m_hasPackage = false;
    PackageMetadata m_meta;
    DependencyCheckResult m_checkResult;

    QString m_statusText;
    StatusSeverity m_statusSeverity = StatusSeverity::Info;

    double m_progress = -1.0;
    QString m_progressText;

    bool m_hasError = false;
    QString m_errorSummary;
    QString m_errorLog;
};

} // namespace QDebi

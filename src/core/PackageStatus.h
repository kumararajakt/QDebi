#pragma once

#include <QString>
#include <QVector>

namespace QDebi {

enum class InstallRelation {
    Unknown,
    NotInstalled,
    SameVersion,
    Upgrade,
    Downgrade
};

enum class DependencyAction {
    Install,
    Upgrade,
    Remove,
    Missing
};

struct DependencyItem {
    QString packageName;
    QString version;
    DependencyAction action = DependencyAction::Install;
    QString reason;
};

struct DependencyCheckResult {
    bool success = false;
    bool satisfiable = false;
    InstallRelation relation = InstallRelation::Unknown;
    QString installedVersion;
    QString summary;
    QVector<DependencyItem> changes;
    QString errorLog; // Populated ONLY when check fails or dependencies are unsatisfiable
};

struct OperationResult {
    bool success = false;
    bool cancelled = false; // True when user cancels pkexec authentication (126/127)
    int exitCode = 0;
    QString errorSummary;
    QString fullLog; // Captured stdout+stderr for error-only ErrorLogPanel
};

} // namespace QDebi

#pragma once

#include "core/PackageMetadata.h"
#include "core/PackageStatus.h"

#include <QObject>

namespace QDebi {

/**
 * @brief Abstract async interface for inspecting system package state and
 *        performing install/remove transactions.
 */
class IPackageBackend : public QObject {
    Q_OBJECT

public:
    explicit IPackageBackend(QObject *parent = nullptr) : QObject(parent) {}
    ~IPackageBackend() override = default;

    virtual bool isAvailable() const = 0;
    virtual bool isMock() const { return false; }

    virtual void checkPackage(const PackageMetadata &meta) = 0;
    virtual void installPackage(const PackageMetadata &meta, InstallRelation relation) = 0;
    virtual void removePackage(const QString &packageName) = 0;
    virtual void cancelCurrentOperation() = 0;

signals:
    void checkFinished(const QDebi::DependencyCheckResult &result);
    void operationProgress(double progress, const QString &statusText);
    void operationFinished(const QDebi::OperationResult &result);
};

} // namespace QDebi

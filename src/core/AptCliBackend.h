#pragma once

#include "core/IPackageBackend.h"

#include <QProcess>

namespace QDebi {

/**
 * @brief Real Debian/Ubuntu backend using dpkg-query, dpkg, apt-get --simulate,
 *        and pkexec + apt-get for privileged transactions.
 */
class AptCliBackend : public IPackageBackend {
    Q_OBJECT

public:
    explicit AptCliBackend(QObject *parent = nullptr);
    ~AptCliBackend() override;

    bool isAvailable() const override;

    void checkPackage(const PackageMetadata &meta) override;
    void installPackage(const PackageMetadata &meta, InstallRelation relation) override;
    void removePackage(const QString &packageName) override;
    void cancelCurrentOperation() override;

private:
    void startPrivilegedApt(const QStringList &aptArgs, const QString &initialStatus);

    QProcess *m_process = nullptr;
    QString m_capturedLog;
    QString m_stdoutBuffer;
    bool m_cancelRequested = false;
};

} // namespace QDebi

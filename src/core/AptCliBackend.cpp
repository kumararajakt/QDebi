#include "core/AptCliBackend.h"
#include "core/AptOutputParser.h"

#include <QFileInfo>
#include <QPointer>
#include <QProcessEnvironment>
#include <QStandardPaths>
#include <QtConcurrent/QtConcurrentRun>

namespace QDebi {

namespace {

struct CmdOutput {
    int exitCode = -1;
    QString stdoutText;
    QString stderrText;
    bool started = false;
};

CmdOutput runSync(const QString &program, const QStringList &args) {
    CmdOutput out;
    QProcess proc;
    QProcessEnvironment env = QProcessEnvironment::systemEnvironment();
    env.insert(QStringLiteral("LC_ALL"), QStringLiteral("C"));
    proc.setProcessEnvironment(env);
    proc.start(program, args);
    if (!proc.waitForStarted(5000)) {
        out.stderrText = QStringLiteral("Failed to start %1: %2").arg(program, proc.errorString());
        return out;
    }
    out.started = true;
    proc.waitForFinished(30000);
    out.exitCode = proc.exitCode();
    out.stdoutText = QString::fromUtf8(proc.readAllStandardOutput());
    out.stderrText = QString::fromUtf8(proc.readAllStandardError());
    return out;
}

bool compareVersions(const QString &lhs, const QString &op, const QString &rhs) {
    const CmdOutput res = runSync(QStringLiteral("dpkg"), {QStringLiteral("--compare-versions"), lhs, op, rhs});
    return res.started && res.exitCode == 0;
}

} // namespace

AptCliBackend::AptCliBackend(QObject *parent)
    : IPackageBackend(parent) {}

AptCliBackend::~AptCliBackend() {
    if (m_process && m_process->state() != QProcess::NotRunning) {
        m_process->kill();
        m_process->waitForFinished(2000);
    }
}

bool AptCliBackend::isAvailable() const {
    return !QStandardPaths::findExecutable(QStringLiteral("dpkg")).isEmpty() &&
           !QStandardPaths::findExecutable(QStringLiteral("dpkg-query")).isEmpty() &&
           !QStandardPaths::findExecutable(QStringLiteral("apt-get")).isEmpty() &&
           !QStandardPaths::findExecutable(QStringLiteral("pkexec")).isEmpty();
}

void AptCliBackend::checkPackage(const PackageMetadata &meta) {
    QPointer<AptCliBackend> self(this);
    QFuture<DependencyCheckResult> future = QtConcurrent::run([meta]() -> DependencyCheckResult {
        DependencyCheckResult result;

        // 1. Check architecture compatibility
        if (meta.architecture != QStringLiteral("all")) {
            QStringList supportedArches;
            const CmdOutput nativeOut = runSync(QStringLiteral("dpkg"), {QStringLiteral("--print-architecture")});
            if (nativeOut.started && nativeOut.exitCode == 0) {
                supportedArches.append(nativeOut.stdoutText.trimmed());
            }
            const CmdOutput foreignOut = runSync(QStringLiteral("dpkg"), {QStringLiteral("--print-foreign-architectures")});
            if (foreignOut.started && foreignOut.exitCode == 0) {
                supportedArches.append(foreignOut.stdoutText.split(QLatin1Char('\n'), Qt::SkipEmptyParts));
            }
            if (!supportedArches.isEmpty() && !supportedArches.contains(meta.architecture)) {
                result.success = true;
                result.satisfiable = false;
                result.relation = InstallRelation::NotInstalled;
                result.summary = QStringLiteral("Error: Wrong architecture '%1' (system supports: %2).")
                                     .arg(meta.architecture, supportedArches.join(QStringLiteral(", ")));
                result.errorLog = result.summary;
                return result;
            }
        }

        // 2. Query currently installed version
        const CmdOutput queryOut = runSync(
            QStringLiteral("dpkg-query"),
            {QStringLiteral("-W"), QStringLiteral("-f=${Status}\n${Version}\n"), meta.packageName});

        const DpkgQueryStatus status = AptOutputParser::parseDpkgQueryStatus(queryOut.stdoutText);
        if (!status.installed) {
            result.relation = InstallRelation::NotInstalled;
        } else {
            result.installedVersion = status.version;
            if (compareVersions(meta.version, QStringLiteral("eq"), status.version)) {
                result.relation = InstallRelation::SameVersion;
            } else if (compareVersions(meta.version, QStringLiteral("gt"), status.version)) {
                result.relation = InstallRelation::Upgrade;
            } else {
                result.relation = InstallRelation::Downgrade;
            }
        }

        // 3. Run unprivileged apt-get --simulate
        const QString absPath = QFileInfo(meta.filePath).absoluteFilePath();
        QStringList simArgs{
            QStringLiteral("--simulate"),
            QStringLiteral("--no-show-upgraded"),
            QStringLiteral("-o"), QStringLiteral("Debug::NoLocking=true"),
            QStringLiteral("install"),
        };
        if (result.relation == InstallRelation::SameVersion) {
            simArgs.append(QStringLiteral("--reinstall"));
        } else if (result.relation == InstallRelation::Downgrade) {
            simArgs.append(QStringLiteral("--allow-downgrades"));
        }
        simArgs.append(absPath);

        const CmdOutput simOut = runSync(QStringLiteral("apt-get"), simArgs);
        if (!simOut.started) {
            result.success = false;
            result.satisfiable = false;
            result.summary = QStringLiteral("Failed to run apt-get simulation.");
            result.errorLog = simOut.stderrText;
            return result;
        }

        const AptSimulateResult parsed = AptOutputParser::parseAptSimulateOutput(
            simOut.stdoutText, simOut.stderrText, simOut.exitCode, meta.packageName);

        result.success = true;
        result.satisfiable = parsed.satisfiable;
        result.summary = parsed.summary;
        result.changes = parsed.changes;
        result.errorLog = parsed.errorLog;
        return result;
    });

    future.then(this, [self](const DependencyCheckResult &res) {
        if (self) {
            emit self->checkFinished(res);
        }
    });
}

void AptCliBackend::installPackage(const PackageMetadata &meta, InstallRelation relation) {
    const QString absPath = QFileInfo(meta.filePath).absoluteFilePath();
    QStringList args{
        QStringLiteral("install"),
        QStringLiteral("-y"),
        QStringLiteral("-o"), QStringLiteral("APT::Status-Fd=1"),
    };
    if (relation == InstallRelation::SameVersion) {
        args.append(QStringLiteral("--reinstall"));
    } else if (relation == InstallRelation::Downgrade) {
        args.append(QStringLiteral("--allow-downgrades"));
    }
    args.append(absPath);

    startPrivilegedApt(args, QStringLiteral("Waiting for authentication..."));
}

void AptCliBackend::removePackage(const QString &packageName) {
    const QStringList args{
        QStringLiteral("remove"),
        QStringLiteral("-y"),
        QStringLiteral("-o"), QStringLiteral("APT::Status-Fd=1"),
        packageName,
    };
    startPrivilegedApt(args, QStringLiteral("Waiting for authentication..."));
}

void AptCliBackend::cancelCurrentOperation() {
    if (m_process && m_process->state() != QProcess::NotRunning) {
        m_cancelRequested = true;
        m_process->terminate();
    }
}

void AptCliBackend::startPrivilegedApt(const QStringList &aptArgs, const QString &initialStatus) {
    if (m_process) {
        m_process->deleteLater();
        m_process = nullptr;
    }

    m_capturedLog.clear();
    m_stdoutBuffer.clear();
    m_cancelRequested = false;

    m_process = new QProcess(this);
    QStringList pkexecArgs{
        QStringLiteral("env"),
        QStringLiteral("DEBIAN_FRONTEND=noninteractive"),
        QStringLiteral("LC_ALL=C"),
        QStringLiteral("apt-get"),
    };
    pkexecArgs.append(aptArgs);

    connect(m_process, &QProcess::readyReadStandardOutput, this, [this]() {
        const QString chunk = QString::fromUtf8(m_process->readAllStandardOutput());
        m_stdoutBuffer.append(chunk);
        qsizetype nl = -1;
        while ((nl = m_stdoutBuffer.indexOf(QLatin1Char('\n'))) >= 0) {
            const QString line = m_stdoutBuffer.left(nl);
            m_stdoutBuffer.remove(0, nl + 1);

            const AptStatusFdEvent ev = AptOutputParser::parseAptStatusFdLine(line);
            if (ev.valid) {
                if (!ev.isError) {
                    emit operationProgress(ev.progress, ev.message);
                } else {
                    m_capturedLog.append(ev.message + QLatin1Char('\n'));
                }
            } else if (!line.trimmed().isEmpty()) {
                m_capturedLog.append(line + QLatin1Char('\n'));
            }
        }
    });

    connect(m_process, &QProcess::readyReadStandardError, this, [this]() {
        const QString chunk = QString::fromUtf8(m_process->readAllStandardError());
        m_capturedLog.append(chunk);
    });

    connect(m_process, &QProcess::finished, this, [this](int exitCode, QProcess::ExitStatus exitStatus) {
        if (!m_stdoutBuffer.trimmed().isEmpty()) {
            m_capturedLog.append(m_stdoutBuffer);
            m_stdoutBuffer.clear();
        }

        OperationResult res;
        res.exitCode = exitCode;

        if (m_cancelRequested || exitCode == 126 || exitCode == 127) {
            res.cancelled = true;
            res.success = false;
        } else if (exitStatus == QProcess::NormalExit && exitCode == 0) {
            res.success = true;
        } else {
            res.success = false;
            res.errorSummary = QStringLiteral("Package operation failed (exit code %1).").arg(exitCode);
            res.fullLog = m_capturedLog.trimmed();
            if (res.fullLog.isEmpty()) {
                res.fullLog = res.errorSummary;
            }
        }

        m_process->deleteLater();
        m_process = nullptr;
        emit operationFinished(res);
    });

    emit operationProgress(-1.0, initialStatus);
    m_process->start(QStringLiteral("pkexec"), pkexecArgs);
}

} // namespace QDebi

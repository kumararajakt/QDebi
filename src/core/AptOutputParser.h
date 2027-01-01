#pragma once

#include "core/PackageStatus.h"

#include <QString>
#include <QVector>

namespace QDebi {

struct DpkgQueryStatus {
    bool installed = false;
    QString version;
};

struct AptSimulateResult {
    bool satisfiable = false;
    QString summary;
    QVector<DependencyItem> changes;
    QString errorLog;
};

struct AptStatusFdEvent {
    bool valid = false;
    bool isError = false;
    double progress = -1.0; // 0.0..1.0, or -1 if indeterminate
    QString message;
};

/**
 * @brief Stateless parsers for dpkg-query, apt-get --simulate, and APT::Status-Fd outputs.
 */
class AptOutputParser {
public:
    static DpkgQueryStatus parseDpkgQueryStatus(const QString &stdoutText);

    static AptSimulateResult parseAptSimulateOutput(const QString &stdoutText,
                                                    const QString &stderrText,
                                                    int exitCode,
                                                    const QString &targetPackage);

    static AptStatusFdEvent parseAptStatusFdLine(const QString &line);
};

} // namespace QDebi

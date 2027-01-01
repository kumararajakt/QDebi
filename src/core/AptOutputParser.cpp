#include "core/AptOutputParser.h"

#include <QRegularExpression>
#include <QStringList>

namespace QDebi {

namespace {

QString combineLogs(const QString &stdoutText, const QString &stderrText) {
    QStringList parts;
    if (!stdoutText.trimmed().isEmpty()) {
        parts.append(stdoutText.trimmed());
    }
    if (!stderrText.trimmed().isEmpty()) {
        parts.append(stderrText.trimmed());
    }
    return parts.join(QStringLiteral("\n"));
}

} // namespace

DpkgQueryStatus AptOutputParser::parseDpkgQueryStatus(const QString &stdoutText) {
    DpkgQueryStatus res;
    const QStringList lines = stdoutText.split(QLatin1Char('\n'));
    if (lines.isEmpty()) {
        return res;
    }

    const QString statusLine = lines.at(0).trimmed();
    // dpkg status format: "<want> <flag> <status>", e.g. "install ok installed"
    const QStringList tokens = statusLine.split(QLatin1Char(' '), Qt::SkipEmptyParts);
    if (tokens.size() >= 3 && tokens.at(2) == QStringLiteral("installed")) {
        res.installed = true;
        if (lines.size() >= 2) {
            res.version = lines.at(1).trimmed();
        }
    }
    return res;
}

AptSimulateResult AptOutputParser::parseAptSimulateOutput(const QString &stdoutText,
                                                          const QString &stderrText,
                                                          int exitCode,
                                                          const QString &targetPackage) {
    AptSimulateResult res;

    // Matches:
    //   Inst pkg (1.2-3 Ubuntu:24.04/noble [amd64])
    //   Inst pkg [1.1-1] (1.2-3 Ubuntu:24.04/noble [amd64])
    static const QRegularExpression instRe(
        QStringLiteral(R"(^Inst\s+(\S+)\s+(?:\[([^\]]+)\]\s+)?\(([^\s\)]+))"));
    // Matches:
    //   Remv pkg [1.2-3]
    //   Remv pkg
    static const QRegularExpression remvRe(
        QStringLiteral(R"(^Remv\s+(\S+)(?:\s+\[([^\]]+)\])?)"));
    // Matches unmet dependency lines such as:
    //   pkg : Depends: libfoo (>= 2.0) but it is not installable
    static const QRegularExpression unmetRe(
        QStringLiteral(R"(^\s*\S+\s*:\s*(PreDepends|Depends|Conflicts|Breaks)\s*:\s*(.+)$)"));

    const QStringList lines = stdoutText.split(QLatin1Char('\n'));
    for (const QString &rawLine : lines) {
        const QString line = rawLine.trimmed();
        if (line.isEmpty()) {
            continue;
        }

        if (const QRegularExpressionMatch m = instRe.match(line); m.hasMatch()) {
            const QString pkg = m.captured(1);
            const QString oldVer = m.captured(2);
            const QString newVer = m.captured(3);
            if (pkg == targetPackage) {
                continue;
            }
            DependencyItem item;
            item.packageName = pkg;
            item.version = newVer;
            item.action = oldVer.isEmpty() ? DependencyAction::Install : DependencyAction::Upgrade;
            if (!oldVer.isEmpty()) {
                item.reason = QStringLiteral("Upgrade from %1").arg(oldVer);
            }
            res.changes.append(std::move(item));
            continue;
        }

        if (const QRegularExpressionMatch m = remvRe.match(line); m.hasMatch()) {
            const QString pkg = m.captured(1);
            const QString oldVer = m.captured(2);
            if (pkg == targetPackage) {
                continue;
            }
            DependencyItem item;
            item.packageName = pkg;
            item.version = oldVer;
            item.action = DependencyAction::Remove;
            item.reason = QStringLiteral("Conflicts with package");
            res.changes.append(std::move(item));
            continue;
        }

        if (exitCode != 0) {
            if (const QRegularExpressionMatch m = unmetRe.match(rawLine); m.hasMatch()) {
                DependencyItem item;
                item.packageName = m.captured(2).section(QStringLiteral(" but "), 0, 0).trimmed();
                item.action = DependencyAction::Missing;
                item.reason = QStringLiteral("%1: %2").arg(m.captured(1), m.captured(2).trimmed());
                res.changes.append(std::move(item));
            }
        }
    }

    if (exitCode == 0) {
        res.satisfiable = true;
        if (res.changes.isEmpty()) {
            res.summary = QStringLiteral("All dependencies are satisfied.");
        } else {
            res.summary = QStringLiteral("Requires %1 additional package change(s).")
                              .arg(res.changes.size());
        }
    } else {
        res.satisfiable = false;
        res.errorLog = combineLogs(stdoutText, stderrText);
        if (!res.changes.isEmpty()) {
            res.summary = QStringLiteral("Error: Dependency is not satisfiable (%1).")
                              .arg(res.changes.first().packageName);
        } else {
            res.summary = QStringLiteral("Error: Dependencies cannot be satisfied.");
        }
    }

    return res;
}

AptStatusFdEvent AptOutputParser::parseAptStatusFdLine(const QString &line) {
    AptStatusFdEvent ev;
    const QString trimmed = line.trimmed();
    if (trimmed.isEmpty()) {
        return ev;
    }

    // Format: <statusType>:<pkg>:<percent>:<message>
    const QStringList parts = trimmed.split(QLatin1Char(':'));
    if (parts.size() < 4) {
        return ev;
    }

    const QString &kind = parts.at(0);
    if (kind != QStringLiteral("pmstatus") &&
        kind != QStringLiteral("dlstatus") &&
        kind != QStringLiteral("pmerror")) {
        return ev;
    }

    bool okPct = false;
    const double pct = parts.at(2).toDouble(&okPct);

    ev.valid = true;
    ev.isError = (kind == QStringLiteral("pmerror"));
    ev.progress = okPct ? qBound(0.0, pct / 100.0, 1.0) : -1.0;
    ev.message = parts.mid(3).join(QLatin1Char(':')).trimmed();
    return ev;
}

} // namespace QDebi

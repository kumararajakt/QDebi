#pragma once

#include "core/PackageMetadata.h"

#include <QString>
#include <QStringList>

namespace QDebi {

struct ControlParseResult {
    bool success = false;
    PackageMetadata metadata;
    QString errorMessage;
};

/**
 * @brief Parses Debian RFC-822 / Deb822 control files into PackageMetadata.
 */
class ControlFileParser {
public:
    static ControlParseResult parse(const QByteArray &rawControl);
    static ControlParseResult parse(const QString &controlText);

    /**
     * @brief Splits a comma-separated Debian dependency field while preserving
     *        version constraints (e.g. "libc6 (>= 2.34)") and alternatives ("a | b").
     */
    static QStringList splitDependencyList(const QString &fieldValue);

    /**
     * @brief Splits a raw Debian Description field into shortDescription and
     *        formatted longDescription paragraphs.
     */
    static void parseDescription(const QString &rawDescription,
                                 QString &shortOut,
                                 QString &longOut);
};

} // namespace QDebi

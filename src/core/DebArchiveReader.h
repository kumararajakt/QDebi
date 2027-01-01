#pragma once

#include "core/PackageMetadata.h"

#include <QString>

namespace QDebi {

struct DebReadResult {
    bool success = false;
    PackageMetadata metadata;
    QString errorMessage;
};

/**
 * @brief Reads Debian .deb archives in-process using libarchive.
 *
 * Inspects debian-binary, extracts and parses control.tar.*, and enumerates
 * entries inside data.tar.* without writing temporary files to disk.
 */
class DebArchiveReader {
public:
    static DebReadResult read(const QString &filePath);
};

} // namespace QDebi

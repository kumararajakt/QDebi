#pragma once

#include <QMap>
#include <QString>
#include <QStringList>
#include <QVector>

namespace QDebi {

/**
 * @brief Represents a single file, directory, or symlink entry inside data.tar.*.
 */
struct DebFileEntry {
    QString path;
    qint64 size = 0;
    QString permissions;
    QString linkTarget;
    bool isDirectory = false;
};

/**
 * @brief Parsed metadata and file listing extracted from a .deb package.
 */
struct PackageMetadata {
    QString filePath;
    qint64 archiveSize = 0;

    QString packageName;
    QString version;
    QString architecture;
    QString maintainer;
    QString section;
    QString priority;
    QString homepage;
    qint64 installedSizeKb = 0;

    QString shortDescription;   // First line of Description
    QString longDescription;    // Remaining formatted paragraphs

    QStringList depends;
    QStringList preDepends;
    QStringList recommends;
    QStringList suggests;
    QStringList conflicts;
    QStringList breaks;
    QStringList replaces;
    QStringList provides;

    QMap<QString, QString> rawFields;
    QVector<DebFileEntry> files;
};

} // namespace QDebi

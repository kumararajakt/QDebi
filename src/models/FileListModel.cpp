#include "models/FileListModel.h"

namespace QDebi {

FileListModel::FileListModel(QObject *parent)
    : QAbstractListModel(parent) {}

int FileListModel::rowCount(const QModelIndex &parent) const {
    if (parent.isValid()) {
        return 0;
    }
    return static_cast<int>(m_files.size());
}

QVariant FileListModel::data(const QModelIndex &index, int role) const {
    if (!index.isValid() || index.row() < 0 || index.row() >= m_files.size()) {
        return {};
    }

    const DebFileEntry &entry = m_files.at(index.row());
    switch (role) {
    case PathRole:
        return entry.path;
    case SizeRole:
        return entry.size;
    case FormattedSizeRole:
        return entry.isDirectory ? QStringLiteral("—") : formatBytes(entry.size);
    case PermissionsRole:
        return entry.permissions;
    case LinkTargetRole:
        return entry.linkTarget;
    case IsDirectoryRole:
        return entry.isDirectory;
    default:
        return {};
    }
}

QHash<int, QByteArray> FileListModel::roleNames() const {
    return {
        {PathRole, "path"},
        {SizeRole, "size"},
        {FormattedSizeRole, "formattedSize"},
        {PermissionsRole, "permissions"},
        {LinkTargetRole, "linkTarget"},
        {IsDirectoryRole, "isDirectory"},
    };
}

void FileListModel::setFiles(const QVector<DebFileEntry> &files) {
    beginResetModel();
    m_files = files;
    endResetModel();
    emit countChanged();
}

void FileListModel::clear() {
    beginResetModel();
    m_files.clear();
    endResetModel();
    emit countChanged();
}

QString FileListModel::formatBytes(qint64 bytes) {
    if (bytes < 1024) {
        return QStringLiteral("%1 B").arg(bytes);
    }
    const double kb = static_cast<double>(bytes) / 1024.0;
    if (kb < 1024.0) {
        return QStringLiteral("%1 KiB").arg(kb, 0, 'f', 1);
    }
    const double mb = kb / 1024.0;
    if (mb < 1024.0) {
        return QStringLiteral("%1 MiB").arg(mb, 0, 'f', 2);
    }
    const double gb = mb / 1024.0;
    return QStringLiteral("%1 GiB").arg(gb, 0, 'f', 2);
}

FileFilterModel::FileFilterModel(QObject *parent)
    : QSortFilterProxyModel(parent) {
    connect(this, &QAbstractItemModel::modelReset, this, &FileFilterModel::countChanged);
    connect(this, &QAbstractItemModel::rowsInserted, this, &FileFilterModel::countChanged);
    connect(this, &QAbstractItemModel::rowsRemoved, this, &FileFilterModel::countChanged);
    connect(this, &QAbstractItemModel::layoutChanged, this, &FileFilterModel::countChanged);
}

void FileFilterModel::setFilterText(const QString &text) {
    if (m_filterText == text) {
        return;
    }
#if QT_VERSION >= QT_VERSION_CHECK(6, 10, 0)
    beginFilterChange();
    m_filterText = text;
    endFilterChange(QSortFilterProxyModel::Direction::Rows);
#else
    m_filterText = text;
    invalidateFilter();
#endif
    emit filterTextChanged();
    emit countChanged();
}

bool FileFilterModel::filterAcceptsRow(int sourceRow, const QModelIndex &sourceParent) const {
    if (m_filterText.trimmed().isEmpty()) {
        return true;
    }
    const QModelIndex idx = sourceModel()->index(sourceRow, 0, sourceParent);
    const QString path = idx.data(FileListModel::PathRole).toString();
    return path.contains(m_filterText.trimmed(), Qt::CaseInsensitive);
}

} // namespace QDebi

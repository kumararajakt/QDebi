#pragma once

#include "core/PackageMetadata.h"

#include <QAbstractListModel>
#include <QSortFilterProxyModel>
#include <QVector>

namespace QDebi {

class FileListModel : public QAbstractListModel {
    Q_OBJECT
    Q_PROPERTY(int count READ rowCount NOTIFY countChanged)

public:
    enum Roles {
        PathRole = Qt::UserRole + 1,
        SizeRole,
        FormattedSizeRole,
        PermissionsRole,
        LinkTargetRole,
        IsDirectoryRole
    };

    explicit FileListModel(QObject *parent = nullptr);

    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role = Qt::DisplayRole) const override;
    QHash<int, QByteArray> roleNames() const override;

    void setFiles(const QVector<DebFileEntry> &files);
    void clear();

    static QString formatBytes(qint64 bytes);

signals:
    void countChanged();

private:
    QVector<DebFileEntry> m_files;
};

class FileFilterModel : public QSortFilterProxyModel {
    Q_OBJECT
    Q_PROPERTY(QString filterText READ filterText WRITE setFilterText NOTIFY filterTextChanged)
    Q_PROPERTY(int count READ rowCount NOTIFY countChanged)

public:
    explicit FileFilterModel(QObject *parent = nullptr);

    QString filterText() const { return m_filterText; }
    void setFilterText(const QString &text);

signals:
    void filterTextChanged();
    void countChanged();

protected:
    bool filterAcceptsRow(int sourceRow, const QModelIndex &sourceParent) const override;

private:
    QString m_filterText;
};

} // namespace QDebi

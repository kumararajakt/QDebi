#pragma once

#include "core/PackageStatus.h"

#include <QAbstractListModel>
#include <QVector>

namespace QDebi {

class DependencyModel : public QAbstractListModel {
    Q_OBJECT
    Q_PROPERTY(int count READ rowCount NOTIFY countChanged)

public:
    enum Roles {
        PackageNameRole = Qt::UserRole + 1,
        VersionRole,
        ActionRole,
        ActionLabelRole,
        ReasonRole
    };

    explicit DependencyModel(QObject *parent = nullptr);

    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role = Qt::DisplayRole) const override;
    QHash<int, QByteArray> roleNames() const override;

    void setItems(const QVector<DependencyItem> &items);
    void clear();

    static QString actionToLabel(DependencyAction action);

signals:
    void countChanged();

private:
    QVector<DependencyItem> m_items;
};

} // namespace QDebi

#include "models/DependencyModel.h"

namespace QDebi {

DependencyModel::DependencyModel(QObject *parent)
    : QAbstractListModel(parent) {}

int DependencyModel::rowCount(const QModelIndex &parent) const {
    if (parent.isValid()) {
        return 0;
    }
    return static_cast<int>(m_items.size());
}

QVariant DependencyModel::data(const QModelIndex &index, int role) const {
    if (!index.isValid() || index.row() < 0 || index.row() >= m_items.size()) {
        return {};
    }

    const DependencyItem &item = m_items.at(index.row());
    switch (role) {
    case PackageNameRole:
        return item.packageName;
    case VersionRole:
        return item.version;
    case ActionRole:
        return static_cast<int>(item.action);
    case ActionLabelRole:
        return actionToLabel(item.action);
    case ReasonRole:
        return item.reason;
    default:
        return {};
    }
}

QHash<int, QByteArray> DependencyModel::roleNames() const {
    return {
        {PackageNameRole, "packageName"},
        {VersionRole, "version"},
        {ActionRole, "action"},
        {ActionLabelRole, "actionLabel"},
        {ReasonRole, "reason"},
    };
}

void DependencyModel::setItems(const QVector<DependencyItem> &items) {
    beginResetModel();
    m_items = items;
    endResetModel();
    emit countChanged();
}

void DependencyModel::clear() {
    beginResetModel();
    m_items.clear();
    endResetModel();
    emit countChanged();
}

QString DependencyModel::actionToLabel(DependencyAction action) {
    switch (action) {
    case DependencyAction::Install:
        return QStringLiteral("Install");
    case DependencyAction::Upgrade:
        return QStringLiteral("Upgrade");
    case DependencyAction::Remove:
        return QStringLiteral("Remove");
    case DependencyAction::Missing:
        return QStringLiteral("Missing / Unsatisfiable");
    }
    return QStringLiteral("Unknown");
}

} // namespace QDebi

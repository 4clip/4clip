#include "GroupModel.h"

#include "InputModel.h"

#include <utility>

namespace take {

GroupModel::GroupModel(InputModel *inputs, QObject *parent)
    : QAbstractListModel(parent)
    , m_inputs(inputs)
{
    Q_ASSERT(inputs);
    // A contagem depende dos inputs: qualquer mudança neles atualiza as abas.
    connect(inputs, &QAbstractItemModel::modelReset, this, &GroupModel::refreshCounts);
    connect(inputs, &QAbstractItemModel::rowsInserted, this, &GroupModel::refreshCounts);
    connect(inputs, &QAbstractItemModel::rowsRemoved, this, &GroupModel::refreshCounts);
    connect(inputs, &QAbstractItemModel::dataChanged, this,
            [this](const QModelIndex &, const QModelIndex &, const QList<int> &roles) {
                if (roles.isEmpty() || roles.contains(InputModel::GroupsRole))
                    refreshCounts();
            });
}

int GroupModel::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : int(m_groups.size());
}

QVariant GroupModel::data(const QModelIndex &index, int role) const
{
    if (!checkIndex(index, CheckIndexOption::IndexIsValid | CheckIndexOption::ParentIsInvalid))
        return {};

    const Group &group = m_groups.at(index.row());
    switch (role) {
    case KeyRole: return group.key;
    case Qt::DisplayRole:
    case LabelRole: return group.label;
    case ColorRole: return group.color;
    case CountRole: return m_inputs ? m_inputs->countInGroup(group.key) : 0;
    default: return {};
    }
}

QHash<int, QByteArray> GroupModel::roleNames() const
{
    return {
        {KeyRole, "key"},
        {LabelRole, "label"},
        {ColorRole, "dotColor"},
        {CountRole, "count"},
    };
}

void GroupModel::setGroups(QList<Group> groups)
{
    beginResetModel();
    m_groups = std::move(groups);
    endResetModel();
}

QVariantList GroupModel::options() const
{
    QVariantList result;
    for (const Group &group : m_groups)
        result.append(QVariantMap{{QStringLiteral("id"), group.key}, {QStringLiteral("name"), group.label}});
    return result;
}

void GroupModel::refreshCounts()
{
    if (m_groups.isEmpty())
        return;
    emit dataChanged(index(0), index(int(m_groups.size()) - 1), {CountRole});
}

} // namespace take

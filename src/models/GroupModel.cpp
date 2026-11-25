#include "GroupModel.h"

#include "InputModel.h"

#include <utility>

namespace fourclip {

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
    emit groupsChanged();
}

void GroupModel::append(const Group &group)
{
    const int row = int(m_groups.size());
    beginInsertRows({}, row, row);
    m_groups.append(group);
    endInsertRows();
    emit groupsChanged();
}

bool GroupModel::update(const Group &group)
{
    const int row = rowOf(group.key);
    if (row < 0)
        return false;
    m_groups[row] = group;
    emit dataChanged(index(row), index(row), {LabelRole, Qt::DisplayRole, ColorRole});
    emit groupsChanged();
    return true;
}

bool GroupModel::move(int from, int to)
{
    const int count = int(m_groups.size());
    if (from < 0 || from >= count || to < 0 || to >= count || from == to)
        return false;
    // beginMoveRows quer a posição de destino "antes de quem", contando com a linha que sai.
    beginMoveRows({}, from, from, {}, to > from ? to + 1 : to);
    m_groups.move(from, to);
    endMoveRows();
    emit groupsChanged();
    return true;
}

bool GroupModel::remove(const QString &key)
{
    const int row = rowOf(key);
    if (row < 0)
        return false;
    beginRemoveRows({}, row, row);
    m_groups.removeAt(row);
    endRemoveRows();
    emit groupsChanged();
    return true;
}

int GroupModel::rowOf(const QString &key) const
{
    for (int row = 0; row < m_groups.size(); ++row) {
        if (m_groups.at(row).key == key)
            return row;
    }
    return -1;
}

const Group *GroupModel::find(const QString &key) const
{
    const int row = rowOf(key);
    return row < 0 ? nullptr : &m_groups.at(row);
}

QVariantList GroupModel::options() const
{
    QVariantList result;
    for (const Group &group : m_groups)
        result.append(QVariantMap{{QStringLiteral("id"), group.key},
                                  {QStringLiteral("name"), group.label},
                                  {QStringLiteral("color"), group.color}});
    return result;
}

void GroupModel::refreshCounts()
{
    if (m_groups.isEmpty())
        return;
    emit dataChanged(index(0), index(int(m_groups.size()) - 1), {CountRole});
}

} // namespace fourclip

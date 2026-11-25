#include "PlaylistModel.h"

#include "InputModel.h"
#include "RundownTime.h"

namespace fourclip {

PlaylistModel::PlaylistModel(const InputModel *inputs, QObject *parent)
    : QAbstractListModel(parent)
    , m_inputs(inputs)
{
    Q_ASSERT(inputs);
    // Nome e número vêm do input: renomear ou reordenar a grade muda a linha da Playlist.
    connect(inputs, &QAbstractItemModel::dataChanged, this,
            [this](const QModelIndex &, const QModelIndex &, const QList<int> &roles) {
                if (roles.isEmpty() || roles.contains(InputModel::NameRole) || roles.contains(InputModel::NumberRole))
                    refreshInputs();
            });
    connect(inputs, &QAbstractItemModel::rowsMoved, this, &PlaylistModel::refreshInputs);
}

int PlaylistModel::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : int(m_entries.size());
}

QVariant PlaylistModel::data(const QModelIndex &index, int role) const
{
    if (!checkIndex(index, CheckIndexOption::IndexIsValid | CheckIndexOption::ParentIsInvalid))
        return {};
    const PlaylistEntry &entry = m_entries.at(index.row());
    switch (role) {
    case InputIdRole: return entry.input;
    case NumberRole: return m_inputs->rowOf(entry.input) + 1;
    case NameRole: {
        const Input *input = m_inputs->find(entry.input);
        return input ? input->name : QString();
    }
    case DurationRole: return RundownTime::formatDuration(entry.durationMs);
    case CurrentRole: return index.row() == m_current;
    default: return {};
    }
}

QHash<int, QByteArray> PlaylistModel::roleNames() const
{
    return {
        {InputIdRole, "inputId"},
        {NumberRole, "number"},
        {NameRole, "name"},
        {DurationRole, "duration"},
        {CurrentRole, "current"},
    };
}

void PlaylistModel::setEntries(const QList<PlaylistEntry> &entries)
{
    beginResetModel();
    m_entries = entries;
    m_current = -1;
    endResetModel();
}

void PlaylistModel::append(const PlaylistEntry &entry)
{
    const int row = int(m_entries.size());
    beginInsertRows({}, row, row);
    m_entries.append(entry);
    endInsertRows();
}

void PlaylistModel::remove(int row)
{
    if (row < 0 || row >= m_entries.size())
        return;
    beginRemoveRows({}, row, row);
    m_entries.removeAt(row);
    if (m_current == row)
        m_current = -1;
    else if (m_current > row)
        --m_current;
    endRemoveRows();
}

void PlaylistModel::move(int from, int to)
{
    if (from < 0 || to < 0 || from >= m_entries.size() || to >= m_entries.size() || from == to)
        return;
    // beginMoveRows conta o destino antes da remoção: descer uma linha é "antes de to + 1".
    beginMoveRows({}, from, from, {}, to > from ? to + 1 : to);
    m_entries.move(from, to);
    m_current = Playlist::indexAfterMove(m_current, from, to);
    endMoveRows();
}

void PlaylistModel::setDuration(int row, int durationMs)
{
    if (row < 0 || row >= m_entries.size() || m_entries.at(row).durationMs == durationMs)
        return;
    m_entries[row].durationMs = durationMs;
    emitRoles(row, {DurationRole});
}

void PlaylistModel::setCurrent(int row)
{
    if (row == m_current)
        return;
    const int previous = m_current;
    m_current = row;
    emitRoles(previous, {CurrentRole});
    emitRoles(row, {CurrentRole});
}

void PlaylistModel::emitRoles(int row, const QList<int> &roles)
{
    if (row < 0 || row >= m_entries.size())
        return;
    const QModelIndex changed = index(row);
    emit dataChanged(changed, changed, roles);
}

void PlaylistModel::refreshInputs()
{
    if (m_entries.isEmpty())
        return;
    emit dataChanged(index(0), index(int(m_entries.size()) - 1), {NumberRole, NameRole});
}

} // namespace fourclip

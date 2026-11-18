#include "InputModel.h"

#include <algorithm>
#include <utility>

namespace take {

InputModel::InputModel(QObject *parent)
    : QAbstractListModel(parent)
{
}

int InputModel::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : int(m_inputs.size());
}

QVariant InputModel::data(const QModelIndex &index, int role) const
{
    if (!checkIndex(index, CheckIndexOption::IndexIsValid | CheckIndexOption::ParentIsInvalid))
        return {};

    const Input &input = m_inputs.at(index.row());
    switch (role) {
    case InputIdRole: return input.id;
    case NumberRole: return index.row() + 1;
    case Qt::DisplayRole:
    case NameRole: return input.name;
    case KindRole: return int(input.kind);
    case DetailRole: return input.detail;
    case SlideTitleRole: return input.slide.title;
    case SlideTextRole: return input.slide.body;
    case GroupsRole: return input.groups;
    case MutedRole: return input.muted;
    case SettingsRole: return input.settings;
    case SequenceIndexRole: return m_sequences.value(input.id, {-1, 0}).first;
    case SequenceCountRole: return m_sequences.value(input.id, {-1, 0}).second;
    case MediaPositionRole: return m_media.value(input.id).positionMs;
    case MediaDurationRole: return m_media.value(input.id).durationMs;
    case MediaStateRole: return m_media.value(input.id).state;
    default: return {};
    }
}

QHash<int, QByteArray> InputModel::roleNames() const
{
    return {
        {InputIdRole, "inputId"},
        {NumberRole, "number"},
        {NameRole, "name"},
        {KindRole, "kind"},
        {DetailRole, "detail"},
        {SlideTitleRole, "slideTitle"},
        {SlideTextRole, "slideText"},
        {GroupsRole, "groups"},
        {MutedRole, "muted"},
        {SettingsRole, "settings"},
        {SequenceIndexRole, "sequenceIndex"},
        {SequenceCountRole, "sequenceCount"},
        {MediaPositionRole, "mediaPosition"},
        {MediaDurationRole, "mediaDuration"},
        {MediaStateRole, "mediaState"},
    };
}

void InputModel::setInputs(QList<Input> inputs)
{
    const bool countChanges = inputs.size() != m_inputs.size();
    beginResetModel();
    m_sequences.clear();
    m_media.clear();
    m_inputs = std::move(inputs);
    endResetModel();
    if (countChanges)
        emit countChanged();
}

void InputModel::append(const Input &input)
{
    const int row = count();
    beginInsertRows({}, row, row);
    m_inputs.append(input);
    endInsertRows();
    emit countChanged();
}

bool InputModel::replace(const Input &input)
{
    const int row = rowOf(input.id);
    if (row < 0)
        return false;
    m_inputs[row] = input;
    const QModelIndex changed = index(row);
    emit dataChanged(changed, changed);
    return true;
}

bool InputModel::remove(InputId id)
{
    const int row = rowOf(id);
    if (row < 0)
        return false;
    beginRemoveRows({}, row, row);
    m_sequences.remove(id);
    m_media.remove(id);
    m_inputs.removeAt(row);
    endRemoveRows();
    // Os inputs depois do removido sobem uma posição: o número da grade muda.
    if (row < count())
        emit dataChanged(index(row), index(count() - 1), {NumberRole});
    emit countChanged();
    return true;
}

void InputModel::setSequencePosition(InputId id, int index, int count)
{
    const int row = rowOf(id);
    if (row < 0 || m_sequences.value(id) == qMakePair(index, count))
        return;
    m_sequences.insert(id, {index, count});
    const QModelIndex changed = this->index(row);
    emit dataChanged(changed, changed, {SequenceIndexRole, SequenceCountRole});
}

void InputModel::setMediaStatus(InputId id, int positionMs, int durationMs, int state)
{
    const int row = rowOf(id);
    const MediaStatus status{positionMs, durationMs, state};
    if (row < 0 || m_media.value(id) == status)
        return;
    m_media.insert(id, status);
    const QModelIndex changed = index(row);
    emit dataChanged(changed, changed, {MediaPositionRole, MediaDurationRole, MediaStateRole});
}

bool InputModel::move(InputId id, int toRow)
{
    const int from = rowOf(id);
    if (from < 0 || toRow < 0 || toRow >= count() || from == toRow)
        return false;
    beginMoveRows({}, from, from, {}, toRow > from ? toRow + 1 : toRow);
    m_inputs.move(from, toRow);
    endMoveRows();
    // Os números da grade (posição) mudam entre as duas linhas.
    emit dataChanged(index(std::min(from, toRow)), index(std::max(from, toRow)), {NumberRole});
    return true;
}

InputId InputModel::nextId() const
{
    InputId highest = 0;
    for (const Input &input : m_inputs)
        highest = std::max(highest, input.id);
    return highest + 1;
}

int InputModel::countOfKind(InputKind::Value kind) const
{
    return int(std::count_if(m_inputs.cbegin(), m_inputs.cend(),
                             [kind](const Input &input) { return input.kind == kind; }));
}

const Input *InputModel::find(InputId id) const
{
    const int row = rowOf(id);
    return row >= 0 ? &m_inputs.at(row) : nullptr;
}

int InputModel::rowOf(InputId id) const
{
    if (id == NoInput)
        return -1;
    for (int row = 0; row < m_inputs.size(); ++row) {
        if (m_inputs.at(row).id == id)
            return row;
    }
    return -1;
}

int InputModel::countInGroup(const QString &groupKey) const
{
    return int(std::count_if(m_inputs.cbegin(), m_inputs.cend(),
                             [&groupKey](const Input &input) { return input.groups.contains(groupKey); }));
}

QVariantMap InputModel::get(int inputId) const
{
    const int row = rowOf(inputId);
    if (row < 0)
        return {};

    const QModelIndex idx = index(row);
    QVariantMap result;
    const QHash<int, QByteArray> roles = roleNames();
    for (auto it = roles.cbegin(); it != roles.cend(); ++it)
        result.insert(QString::fromLatin1(it.value()), data(idx, it.key()));
    return result;
}

QString InputModel::label(int inputId) const
{
    const int row = rowOf(inputId);
    if (row < 0)
        return {}; // o QML mostra "Nenhum input" (traduzido lá, atualiza ao trocar o idioma)
    return QStringLiteral("%1 · %2").arg(row + 1).arg(m_inputs.at(row).name);
}

void InputModel::toggleMute(int inputId)
{
    const int row = rowOf(inputId);
    if (row < 0)
        return;

    m_inputs[row].muted = !m_inputs[row].muted;
    const QModelIndex changed = index(row);
    emit dataChanged(changed, changed, {MutedRole});
}

} // namespace take

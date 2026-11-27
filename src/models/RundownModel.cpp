#include "RundownModel.h"

#include "InputModel.h"
#include "RundownTime.h"
#include "RundownTimeline.h"

#include <algorithm>
#include <limits>

namespace fourclip {

namespace {

constexpr qint64 MsPerMinute = 60 * 1000;

const QList<int> &structureRoles()
{
    static const QList<int> roles{
        RundownModel::DurationRole,       RundownModel::HasMediaRole,       RundownModel::BlockIdRole,
        RundownModel::BlockNameRole,      RundownModel::BlockTimeRole,      RundownModel::BlockAutoAdvanceRole,
        RundownModel::BlockFirstRole,     RundownModel::BlockLastRole,      RundownModel::BlockSizeRole,
        RundownModel::BlockFullCountRole, RundownModel::CompactRole,        RundownModel::BlockFixedTimeRole,
        RundownModel::BlockLateRole,      RundownModel::FixedTimeRole,      RundownModel::AirLimitRole,
        RundownModel::OverlayCountRole,   RundownModel::BlockEndTimeRole,
    };
    return roles;
}

// Item que continua (mesmo id) com outro rótulo: só com outra programação aberta, porque os
// ids de item se repetem entre presets. Itens novos chegam pelo beginInsertRows.
bool cueLabelsChanged(const QList<RundownItem> &before, const QList<RundownItem> &after)
{
    return std::any_of(after.cbegin(), after.cend(), [&before](const RundownItem &item) {
        const auto old = std::find_if(before.cbegin(), before.cend(),
                                      [&item](const RundownItem &b) { return b.id == item.id; });
        return old != before.cend() && old->cue.label != item.cue.label;
    });
}

// Distância ao item de referência; empate: o que vem depois ganha (é o que vai ao ar a seguir).
int focusKey(int row, int anchor)
{
    const int distance = row - anchor;
    return distance >= 0 ? 2 * distance : -2 * distance + 1;
}

} // namespace

RundownModel::RundownModel(const InputModel *inputs, QObject *parent)
    : QAbstractListModel(parent)
    , m_inputs(inputs)
{
    connect(inputs, &QAbstractItemModel::dataChanged, this,
            [this](const QModelIndex &, const QModelIndex &, const QList<int> &roles) {
                if (roles.isEmpty() || roles.contains(InputModel::NameRole) || roles.contains(InputModel::NumberRole)
                    || roles.contains(InputModel::KindRole))
                    emitRoles({NumberRole, NameRole, KindRole});
                if (roles.isEmpty() || roles.contains(InputModel::MediaDurationRole))
                    refreshTiming();
            });
    connect(inputs, &QAbstractItemModel::modelReset, this, &RundownModel::refreshInputs);
    connect(inputs, &QAbstractItemModel::rowsRemoved, this, &RundownModel::refreshInputs);
    connect(inputs, &QAbstractItemModel::rowsInserted, this, &RundownModel::refreshInputs);
    connect(inputs, &QAbstractItemModel::rowsMoved, this, &RundownModel::refreshInputs);
}

int RundownModel::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : int(m_rundown.items.size());
}

QVariant RundownModel::data(const QModelIndex &index, int role) const
{
    if (!checkIndex(index, CheckIndexOption::IndexIsValid | CheckIndexOption::ParentIsInvalid))
        return {};
    const int row = index.row();
    const RundownItem &item = m_rundown.items.at(row);
    switch (role) {
    case ItemIdRole: return item.id;
    case InputIdRole: return item.input;
    case NumberRole: return inputData(item.input, InputModel::NumberRole).toInt();
    case NameRole: return inputData(item.input, InputModel::NameRole).toString();
    case KindRole: return inputData(item.input, InputModel::KindRole);
    case DurationRole: return RundownTime::formatDuration(m_durationsMs.value(row));
    case HasMediaRole: return mediaDurationMs(item.input) > 0;
    case CompactRole: return m_compact.value(row);
    case OnAirRole: return item.id == m_marks.onAir;
    case PreviewRole: return item.id == m_marks.preview && item.id != m_marks.onAir;
    case NextRole: return item.id == m_marks.next;
    case SelectedRole: return m_marks.selected.contains(item.id);
    case CueRole: return item.cue.label;
    case FixedTimeRole:
        return item.fixedMinute == NoFixedMinute ? QString() : RundownTime::formatClock(item.fixedMinute * MsPerMinute);
    case AirLimitRole: return item.airLimitMs > 0 ? RundownTime::formatDuration(item.airLimitMs) : QString();
    case OverlayCountRole:
        return int(std::count_if(item.overlays.cbegin(), item.overlays.cend(), [](InputId i) { return i != NoInput; }));
    case StartTimeRole:
    case EndTimeRole:
    case LateRole: return timingData(row, role);
    default: return blockData(row, role);
    }
}

QHash<int, QByteArray> RundownModel::roleNames() const
{
    return {
        {ItemIdRole, "itemId"},
        {InputIdRole, "inputId"},
        {NumberRole, "number"},
        {NameRole, "name"},
        {KindRole, "kind"},
        {DurationRole, "duration"},
        {HasMediaRole, "hasMedia"},
        {BlockIdRole, "blockId"},
        {BlockNameRole, "blockName"},
        {BlockTimeRole, "blockTime"},
        {BlockFixedTimeRole, "blockFixedTime"},
        {BlockLateRole, "blockLate"},
        {BlockAutoAdvanceRole, "blockAutoAdvance"},
        {BlockFirstRole, "blockFirst"},
        {BlockLastRole, "blockLast"},
        {BlockSizeRole, "blockSize"},
        {BlockFullCountRole, "blockFullCount"},
        {CompactRole, "compact"},
        {OnAirRole, "onAir"},
        {PreviewRole, "inPreview"},
        {NextRole, "isNext"},
        {SelectedRole, "selected"},
        {CueRole, "cue"},
        {StartTimeRole, "startTime"},
        {EndTimeRole, "endTime"},
        {FixedTimeRole, "fixedTime"},
        {LateRole, "late"},
        {AirLimitRole, "airLimit"},
        {OverlayCountRole, "overlayCount"},
        {BlockEndTimeRole, "blockEndTime"},
        {BlockOverrunRole, "blockOverrun"},
    };
}

void RundownModel::sync(const Rundown &rundown)
{
    const bool cuesChanged = cueLabelsChanged(m_rundown.items, rundown.items);
    syncRows(rundown.items);
    m_rundown = rundown;
    refreshTiming();
    refreshCompact();
    emitRoles(structureRoles());
    if (cuesChanged)
        emitRoles({CueRole});
}

void RundownModel::setMarks(const RundownMarks &marks)
{
    if (marks == m_marks)
        return;
    m_marks = marks;
    refreshCompact();
    emitRoles({OnAirRole, PreviewRole, NextRole, SelectedRole, CompactRole, BlockFullCountRole});
}

void RundownModel::setFullCapacity(int capacity)
{
    capacity = std::max(0, capacity);
    if (capacity == m_fullCapacity)
        return;
    m_fullCapacity = capacity;
    emit fullCapacityChanged();
    refreshCompact();
    emitRoles({CompactRole, BlockFullCountRole});
}

QList<RundownItemId> RundownModel::order() const
{
    QList<RundownItemId> ids;
    for (const RundownItem &item : m_rundown.items)
        ids.append(item.id);
    return ids;
}

// Remove o que saiu; os itens que já estão na ordem certa entre si (a maior subsequência
// crescente) ficam parados; cada um dos outros vai para logo depois do seu antecessor no
// destino (beginMoveRows) ou entra ali (beginInsertRows). Arrastar um item = um movimento.
void RundownModel::syncRows(const QList<RundownItem> &items)
{
    QList<RundownItem> &rows = m_rundown.items;
    for (int row = int(rows.size()) - 1; row >= 0; --row) {
        const RundownItemId id = rows.at(row).id;
        if (std::none_of(items.cbegin(), items.cend(), [id](const RundownItem &i) { return i.id == id; })) {
            beginRemoveRows({}, row, row);
            rows.removeAt(row);
            endRemoveRows();
        }
    }
    const QList<RundownItemId> still = settledIds(items);
    for (int target = 0; target < items.size(); ++target) {
        if (!still.contains(items.at(target).id))
            placeAfterPredecessor(items, target);
    }
    for (int target = 0; target < items.size(); ++target)
        rows[target] = items.at(target);
}

void RundownModel::placeAfterPredecessor(const QList<RundownItem> &items, int target)
{
    QList<RundownItem> &rows = m_rundown.items;
    const int destination = target == 0 ? 0 : m_rundown.indexOf(items.at(target - 1).id) + 1;
    const int current = m_rundown.indexOf(items.at(target).id);
    if (current < 0) {
        beginInsertRows({}, destination, destination);
        rows.insert(destination, items.at(target));
        endInsertRows();
    } else if (current != destination && current != destination - 1) {
        beginMoveRows({}, current, current, {}, destination);
        rows.move(current, current < destination ? destination - 1 : destination);
        endMoveRows();
    }
}

// Ids que ficam parados: a maior subsequência (na ordem de destino) cujas linhas atuais crescem.
QList<RundownItemId> RundownModel::settledIds(const QList<RundownItem> &items) const
{
    QList<RundownItemId> ids;
    QList<int> rows;
    for (const RundownItem &item : items) {
        const int row = m_rundown.indexOf(item.id);
        if (row >= 0) {
            ids.append(item.id);
            rows.append(row);
        }
    }
    QList<int> length(rows.size(), 1);
    QList<int> previous(rows.size(), -1);
    int best = -1;
    for (int i = 0; i < rows.size(); ++i) {
        for (int j = 0; j < i; ++j) {
            if (rows.at(j) < rows.at(i) && length.at(j) + 1 > length.at(i)) {
                length[i] = length.at(j) + 1;
                previous[i] = j;
            }
        }
        if (best < 0 || length.at(i) > length.at(best))
            best = i;
    }
    QList<RundownItemId> settled;
    for (int i = best; i >= 0; i = previous.at(i))
        settled.prepend(ids.at(i));
    return settled;
}

void RundownModel::refreshInputs()
{
    emitRoles({NumberRole, NameRole, KindRole});
    refreshTiming();
}

void RundownModel::refreshTiming()
{
    QList<int> durations;
    for (const RundownItem &item : std::as_const(m_rundown.items)) {
        const int media = mediaDurationMs(item.input);
        durations.append(item.airLimitMs > 0 ? item.airLimitMs : (media > 0 ? media : item.plannedMs));
    }
    const RundownTimeline::Plan plan = RundownTimeline::plan(m_rundown, durations);
    if (durations == m_durationsMs && plan.startsMs == m_startsMs && plan.lateBlocks == m_lateBlocks
        && plan.lateItems == m_lateItems && plan.overrunBlocks == m_overrunBlocks)
        return;
    m_durationsMs = durations;
    m_startsMs = plan.startsMs;
    m_lateBlocks = plan.lateBlocks;
    m_lateItems = plan.lateItems;
    m_overrunBlocks = plan.overrunBlocks;
    emitRoles({DurationRole, HasMediaRole, BlockTimeRole, BlockLateRole, StartTimeRole, EndTimeRole, LateRole,
               BlockOverrunRole});
}

void RundownModel::refreshCompact()
{
    const int count = int(m_rundown.items.size());
    int anchor = m_rundown.indexOf(m_marks.onAir);
    if (anchor < 0)
        anchor = std::max(0, m_rundown.indexOf(m_marks.preview));
    QList<int> keys;
    for (int row = 0; row < count; ++row)
        keys.append(focusKey(row, anchor));
    QList<int> sorted = keys;
    std::sort(sorted.begin(), sorted.end());
    const int threshold = m_fullCapacity >= count ? std::numeric_limits<int>::max() : (m_fullCapacity > 0 ? sorted.at(m_fullCapacity - 1) : -1);
    m_compact.clear();
    for (const int key : std::as_const(keys))
        m_compact.append(key > threshold);
}

void RundownModel::emitRoles(const QList<int> &roles)
{
    if (!m_rundown.items.isEmpty())
        emit dataChanged(index(0), index(int(m_rundown.items.size()) - 1), roles);
}

int RundownModel::mediaDurationMs(InputId input) const
{
    return inputData(input, InputModel::MediaDurationRole).toInt();
}

QVariant RundownModel::timingData(int row, int role) const
{
    const qint64 start = qint64(m_rundown.startMinute) * MsPerMinute + m_startsMs.value(row);
    switch (role) {
    case StartTimeRole: return RundownTime::formatClock(start);
    case EndTimeRole: return RundownTime::formatClock(start + m_durationsMs.value(row));
    case LateRole: return m_lateItems.contains(m_rundown.items.at(row).id);
    default: return {};
    }
}

// Vazio enquanto o input apagado ainda não saiu da programação.
QVariant RundownModel::inputData(InputId input, int role) const
{
    const int row = m_inputs->rowOf(input);
    return row < 0 ? QVariant() : m_inputs->data(m_inputs->index(row), role);
}

QVariant RundownModel::blockData(int row, int role) const
{
    const RundownItem &item = m_rundown.items.at(row);
    const RundownBlock *block = m_rundown.block(item.block);
    const Block range = blockRange(row);
    const qint64 start = qint64(m_rundown.startMinute) * MsPerMinute;
    switch (role) {
    case BlockIdRole: return item.block;
    case BlockNameRole: return block ? block->name : QString();
    case BlockAutoAdvanceRole: return block && block->autoAdvance;
    case BlockFixedTimeRole:
        return block && block->fixedMinute != NoFixedMinute ? RundownTime::formatClock(block->fixedMinute * MsPerMinute)
                                                            : QString();
    case BlockLateRole: return block && m_lateBlocks.contains(block->id);
    case BlockEndTimeRole:
        return block && block->endMinute != NoFixedMinute ? RundownTime::formatClock(block->endMinute * MsPerMinute)
                                                          : QString();
    case BlockOverrunRole: return block && m_overrunBlocks.contains(block->id);
    case BlockFirstRole: return block && range.first == row;
    case BlockLastRole: return block && range.last == row;
    case BlockSizeRole: return block ? range.last - range.first + 1 : 0;
    case BlockFullCountRole: return int(std::count(m_compact.cbegin() + std::min(range.first, int(m_compact.size())),
                                                   m_compact.cbegin() + std::min(range.last + 1, int(m_compact.size())),
                                                   false));
    case BlockTimeRole: {
        // Com hora de fim marcada, o bloco acaba nela (na hora, a programação segue).
        const qint64 end = block && block->endMinute != NoFixedMinute
                               ? qint64(block->endMinute) * MsPerMinute
                               : start + m_startsMs.value(range.last) + m_durationsMs.value(range.last);
        return QStringLiteral("%1–%2").arg(RundownTime::formatClock(start + m_startsMs.value(range.first)),
                                           RundownTime::formatClock(end));
    }
    default: return {};
    }
}

RundownModel::Block RundownModel::blockRange(int row) const
{
    Block range{row, row};
    const RundownBlockId block = m_rundown.items.at(row).block;
    if (block == NoBlock)
        return range;
    while (m_rundown.blockAt(range.first - 1) == block)
        --range.first;
    while (m_rundown.blockAt(range.last + 1) == block)
        ++range.last;
    return range;
}

} // namespace fourclip

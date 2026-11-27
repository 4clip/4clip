#include "RundownEditor.h"

#include <QSet>

#include <algorithm>

namespace fourclip {

RundownEditor::RundownEditor(Rundown &rundown)
    : m_rundown(rundown)
{
}

RundownItemId RundownEditor::add(InputId input, const RundownCue &cue)
{
    const RundownItemId id = m_rundown.nextItemId();
    m_rundown.items.append({id, input, Rundown::DefaultPlannedMs, NoBlock, cue});
    return id;
}

bool RundownEditor::remove(const QList<RundownItemId> &ids)
{
    const auto removed = m_rundown.items.removeIf([&ids](const RundownItem &item) { return ids.contains(item.id); });
    normalize();
    return removed > 0;
}

// Overlay de input apagado também sai do item (o item fica).
bool RundownEditor::keepInputs(const std::function<bool(InputId)> &exists)
{
    const Rundown before = m_rundown;
    m_rundown.items.removeIf([&exists](const RundownItem &item) { return !exists(item.input); });
    for (RundownItem &item : m_rundown.items) {
        for (InputId &overlay : item.overlays) {
            if (overlay != NoInput && !exists(overlay))
                overlay = NoInput;
        }
    }
    normalize();
    return m_rundown != before;
}

bool RundownEditor::move(RundownItemId id, int toIndex, RundownBlockId block)
{
    const int from = m_rundown.indexOf(id);
    if (from < 0)
        return false;
    const Rundown before = m_rundown;
    RundownItem item = m_rundown.items.takeAt(from);
    const int at = std::clamp(toIndex > from ? toIndex - 1 : toIndex, 0, int(m_rundown.items.size()));
    item.block = resolveBlock(at, block);
    m_rundown.items.insert(at, item);
    normalize();
    return m_rundown != before;
}

bool RundownEditor::dropOn(RundownItemId dragged, RundownItemId target, const QString &newBlockName)
{
    const int from = m_rundown.indexOf(dragged);
    const int at = m_rundown.indexOf(target);
    if (from < 0 || at < 0 || dragged == target)
        return false;
    const Rundown before = m_rundown;
    RundownBlockId block = m_rundown.items.at(at).block;
    if (block != NoBlock && block == m_rundown.items.at(from).block) {
        move(dragged, from < at ? at + 1 : at, block);
        return m_rundown != before;
    }
    if (block == NoBlock) {
        block = createBlock(newBlockName);
        m_rundown.items[at].block = block;
    }
    move(dragged, from < at ? at : at + 1, block);
    return m_rundown != before;
}

bool RundownEditor::moveBlock(RundownBlockId id, int toIndex)
{
    const auto [first, last] = m_rundown.blockRange(id);
    if (first < 0 || (toIndex >= first && toIndex <= last + 1))
        return false;
    const RundownBlockId host = m_rundown.blockAt(toIndex);
    if (host != NoBlock && m_rundown.blockAt(toIndex - 1) == host)
        toIndex = m_rundown.blockRange(host).first;
    const Rundown before = m_rundown;
    const QList<RundownItem> moving = m_rundown.items.mid(first, last - first + 1);
    m_rundown.items.remove(first, moving.size());
    const int at = std::clamp(toIndex > last ? toIndex - int(moving.size()) : toIndex, 0, int(m_rundown.items.size()));
    for (int i = 0; i < moving.size(); ++i)
        m_rundown.items.insert(at + i, moving.at(i));
    normalize();
    return m_rundown != before;
}

RundownBlockId RundownEditor::group(const QList<RundownItemId> &ids, const QString &name)
{
    const QList<int> indexes = sortedIndexes(ids);
    if (indexes.isEmpty())
        return NoBlock;
    const RundownBlockId block = createBlock(name);
    QList<RundownItem> picked;
    for (const int index : indexes)
        picked.append(m_rundown.items.at(index));
    for (auto index = indexes.crbegin(); index != indexes.crend(); ++index)
        m_rundown.items.removeAt(*index);
    for (int i = 0; i < picked.size(); ++i) {
        picked[i].block = block;
        m_rundown.items.insert(indexes.first() + i, picked.at(i));
    }
    normalize();
    return block;
}

bool RundownEditor::ungroup(const QList<RundownItemId> &ids)
{
    const Rundown before = m_rundown;
    for (const int index : sortedIndexes(ids))
        m_rundown.items[index].block = NoBlock;
    normalize();
    return m_rundown != before;
}

bool RundownEditor::renameBlock(RundownBlockId id, const QString &name)
{
    RundownBlock *block = m_rundown.block(id);
    const QString trimmed = name.trimmed();
    if (!block || trimmed.isEmpty() || block->name == trimmed)
        return false;
    block->name = trimmed;
    return true;
}

bool RundownEditor::setAutoAdvance(RundownBlockId id, bool enabled)
{
    RundownBlock *block = m_rundown.block(id);
    if (!block || block->autoAdvance == enabled)
        return false;
    block->autoAdvance = enabled;
    return true;
}

bool RundownEditor::setFixedMinute(RundownBlockId id, int minute)
{
    RundownBlock *block = m_rundown.block(id);
    if (!block || !Rundown::validMinute(minute) || block->fixedMinute == minute)
        return false;
    block->fixedMinute = minute;
    return true;
}

bool RundownEditor::setEndMinute(RundownBlockId id, int minute)
{
    RundownBlock *block = m_rundown.block(id);
    if (!block || !Rundown::validMinute(minute) || block->endMinute == minute)
        return false;
    block->endMinute = minute;
    return true;
}

bool RundownEditor::setItemFixedMinute(RundownItemId id, int minute)
{
    RundownItem *item = find(id);
    if (!item || !Rundown::validMinute(minute) || item->fixedMinute == minute)
        return false;
    item->fixedMinute = minute;
    return true;
}

bool RundownEditor::setPlannedMs(RundownItemId id, int plannedMs)
{
    RundownItem *item = find(id);
    const int clamped = std::clamp(plannedMs, 0, Rundown::MaxDurationMs);
    if (!item || item->plannedMs == clamped)
        return false;
    item->plannedMs = clamped;
    return true;
}

bool RundownEditor::setAirLimitMs(RundownItemId id, int limitMs)
{
    RundownItem *item = find(id);
    const int clamped = std::clamp(limitMs, 0, Rundown::MaxDurationMs);
    if (!item || item->airLimitMs == clamped)
        return false;
    item->airLimitMs = clamped;
    return true;
}

bool RundownEditor::setOverlay(RundownItemId id, int channel, InputId input)
{
    RundownItem *item = find(id);
    if (!item || channel < 0 || channel >= RundownOverlayChannels || item->input == input
        || item->overlays.at(channel) == input)
        return false;
    item->overlays[channel] = input;
    return true;
}

bool RundownEditor::setStartMinute(int minute)
{
    if (minute < 0 || minute >= Rundown::MinutesPerDay || minute == m_rundown.startMinute)
        return false;
    m_rundown.startMinute = minute;
    return true;
}

void RundownEditor::normalize()
{
    fixIds();
    splitBrokenBlocks();
    dropEmptyBlocks();
}

QList<int> RundownEditor::sortedIndexes(const QList<RundownItemId> &ids) const
{
    QList<int> indexes;
    for (const RundownItemId id : ids) {
        const int index = m_rundown.indexOf(id);
        if (index >= 0 && !indexes.contains(index))
            indexes.append(index);
    }
    std::sort(indexes.begin(), indexes.end());
    return indexes;
}

// `index` é a posição de inserção com o item já fora da lista.
RundownBlockId RundownEditor::resolveBlock(int index, RundownBlockId requested) const
{
    const RundownBlockId left = m_rundown.blockAt(index - 1);
    const RundownBlockId right = m_rundown.blockAt(index);
    if (left != NoBlock && left == right)
        return left;
    if (requested != NoBlock && (left == requested || right == requested))
        return requested;
    return NoBlock;
}

RundownBlockId RundownEditor::createBlock(const QString &name)
{
    const RundownBlockId id = m_rundown.nextBlockId();
    m_rundown.blocks.append({id, name, false, NoFixedMinute});
    return id;
}

RundownItem *RundownEditor::find(RundownItemId id)
{
    const int index = m_rundown.indexOf(id);
    return index < 0 ? nullptr : &m_rundown.items[index];
}

// Ids de item únicos e positivos; itens apontando para bloco que não existe saem do bloco.
void RundownEditor::fixIds()
{
    QSet<RundownBlockId> blockIds;
    m_rundown.blocks.removeIf([&blockIds](const RundownBlock &block) {
        const bool invalid = block.id <= NoBlock || blockIds.contains(block.id);
        blockIds.insert(block.id);
        return invalid;
    });
    QSet<RundownItemId> itemIds;
    RundownItemId next = m_rundown.nextItemId();
    for (RundownItem &item : m_rundown.items) {
        if (item.id <= NoRundownItem || itemIds.contains(item.id))
            item.id = next++;
        itemIds.insert(item.id);
        if (!blockIds.contains(item.block))
            item.block = NoBlock;
    }
}

// Um bloco que reaparece depois de outro trecho vira um bloco novo (cópia de nome e ajuste).
void RundownEditor::splitBrokenBlocks()
{
    QSet<RundownBlockId> closed;
    RundownBlockId run = NoBlock;
    RundownBlockId replacement = NoBlock;
    for (RundownItem &item : m_rundown.items) {
        const RundownBlockId original = item.block;
        if (original != run) {
            closed.insert(run);
            run = original;
            replacement = original;
            if (original != NoBlock && closed.contains(original)) {
                const RundownBlock copy = *m_rundown.block(original);
                replacement = createBlock(copy.name);
                m_rundown.block(replacement)->autoAdvance = copy.autoAdvance;
            }
        }
        item.block = replacement;
    }
}

void RundownEditor::dropEmptyBlocks()
{
    QSet<RundownBlockId> used;
    for (const RundownItem &item : std::as_const(m_rundown.items))
        used.insert(item.block);
    m_rundown.blocks.removeIf([&used](const RundownBlock &block) { return !used.contains(block.id); });
}

} // namespace fourclip

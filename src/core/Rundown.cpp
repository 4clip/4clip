#include "Rundown.h"

#include <algorithm>

namespace fourclip {

namespace {

QVariantMap cueToMap(const RundownCue &cue)
{
    return {
        {QStringLiteral("action"), cue.action},
        {QStringLiteral("params"), cue.params},
        {QStringLiteral("key"), cue.key},
        {QStringLiteral("label"), cue.label},
    };
}

// Sem chave ou sem ação: item comum (presets antigos não têm "cue").
RundownCue cueFromMap(const QVariantMap &map)
{
    RundownCue cue;
    cue.action = map.value(QStringLiteral("action")).toString();
    if (cue.action.isEmpty())
        return {};
    cue.params = map.value(QStringLiteral("params")).toMap();
    cue.key = map.value(QStringLiteral("key")).toString();
    cue.label = map.value(QStringLiteral("label")).toString();
    return cue;
}

QVariantMap itemToMap(const RundownItem &item)
{
    QVariantMap map{
        {QStringLiteral("id"), item.id},
        {QStringLiteral("input"), item.input},
        {QStringLiteral("plannedMs"), item.plannedMs},
        {QStringLiteral("block"), item.block},
    };
    if (!item.cue.isEmpty())
        map.insert(QStringLiteral("cue"), cueToMap(item.cue));
    return map;
}

RundownItem itemFromMap(const QVariantMap &map)
{
    RundownItem item;
    item.id = map.value(QStringLiteral("id")).toInt();
    item.input = map.value(QStringLiteral("input"), NoInput).toInt();
    item.plannedMs = std::max(0, map.value(QStringLiteral("plannedMs"), Rundown::DefaultPlannedMs).toInt());
    item.block = map.value(QStringLiteral("block"), NoBlock).toInt();
    item.cue = cueFromMap(map.value(QStringLiteral("cue")).toMap());
    return item;
}

QVariantMap blockToMap(const RundownBlock &block)
{
    QVariantMap map{
        {QStringLiteral("id"), block.id},
        {QStringLiteral("name"), block.name},
        {QStringLiteral("autoAdvance"), block.autoAdvance},
    };
    if (block.fixedMinute != NoFixedMinute)
        map.insert(QStringLiteral("fixedMinute"), block.fixedMinute);
    return map;
}

// Hora marcada fora do dia: sem hora marcada (presets antigos não têm a chave).
int fixedMinuteFromMap(const QVariantMap &map)
{
    const int minute = map.value(QStringLiteral("fixedMinute"), NoFixedMinute).toInt();
    return minute >= 0 && minute < Rundown::MinutesPerDay ? minute : NoFixedMinute;
}

RundownBlock blockFromMap(const QVariantMap &map)
{
    return {map.value(QStringLiteral("id")).toInt(), map.value(QStringLiteral("name")).toString(),
            map.value(QStringLiteral("autoAdvance")).toBool(), fixedMinuteFromMap(map)};
}

} // namespace

int Rundown::indexOf(RundownItemId id) const
{
    const auto found = std::find_if(items.cbegin(), items.cend(), [id](const RundownItem &i) { return i.id == id; });
    return found == items.cend() ? -1 : int(found - items.cbegin());
}

const RundownItem *Rundown::item(RundownItemId id) const
{
    const int index = indexOf(id);
    return index < 0 ? nullptr : &items.at(index);
}

const RundownBlock *Rundown::block(RundownBlockId id) const
{
    const auto found = std::find_if(blocks.cbegin(), blocks.cend(), [id](const RundownBlock &b) { return b.id == id; });
    return found == blocks.cend() ? nullptr : &*found;
}

RundownBlock *Rundown::block(RundownBlockId id)
{
    const auto found = std::find_if(blocks.begin(), blocks.end(), [id](const RundownBlock &b) { return b.id == id; });
    return found == blocks.end() ? nullptr : &*found;
}

RundownBlockId Rundown::blockAt(int index) const
{
    return index >= 0 && index < items.size() ? items.at(index).block : NoBlock;
}

RundownItemId Rundown::nextItemId() const
{
    RundownItemId highest = NoRundownItem;
    for (const RundownItem &item : items)
        highest = std::max(highest, item.id);
    return highest + 1;
}

RundownBlockId Rundown::nextBlockId() const
{
    RundownBlockId highest = NoBlock;
    for (const RundownBlock &block : blocks)
        highest = std::max(highest, block.id);
    return highest + 1;
}

QVariantMap Rundown::toMap() const
{
    QVariantList itemList;
    for (const RundownItem &item : items)
        itemList.append(itemToMap(item));
    QVariantList blockList;
    for (const RundownBlock &block : blocks)
        blockList.append(blockToMap(block));
    return {
        {QStringLiteral("startMinute"), startMinute},
        {QStringLiteral("items"), itemList},
        {QStringLiteral("blocks"), blockList},
    };
}

// Lê sem confiar no arquivo: o RundownEditor normaliza depois (ids repetidos, blocos órfãos).
Rundown Rundown::fromMap(const QVariantMap &map)
{
    Rundown rundown;
    rundown.startMinute = std::clamp(map.value(QStringLiteral("startMinute"), DefaultStartMinute).toInt(), 0,
                                     MinutesPerDay - 1);
    for (const QVariant &value : map.value(QStringLiteral("items")).toList())
        rundown.items.append(itemFromMap(value.toMap()));
    for (const QVariant &value : map.value(QStringLiteral("blocks")).toList())
        rundown.blocks.append(blockFromMap(value.toMap()));
    return rundown;
}

} // namespace fourclip

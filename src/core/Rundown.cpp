#include "Rundown.h"

#include <algorithm>

namespace take {

namespace {

QVariantMap itemToMap(const RundownItem &item)
{
    return {
        {QStringLiteral("id"), item.id},
        {QStringLiteral("input"), item.input},
        {QStringLiteral("plannedMs"), item.plannedMs},
        {QStringLiteral("block"), item.block},
    };
}

RundownItem itemFromMap(const QVariantMap &map)
{
    RundownItem item;
    item.id = map.value(QStringLiteral("id")).toInt();
    item.input = map.value(QStringLiteral("input"), NoInput).toInt();
    item.plannedMs = std::max(0, map.value(QStringLiteral("plannedMs"), Rundown::DefaultPlannedMs).toInt());
    item.block = map.value(QStringLiteral("block"), NoBlock).toInt();
    return item;
}

QVariantMap blockToMap(const RundownBlock &block)
{
    return {
        {QStringLiteral("id"), block.id},
        {QStringLiteral("name"), block.name},
        {QStringLiteral("autoAdvance"), block.autoAdvance},
    };
}

RundownBlock blockFromMap(const QVariantMap &map)
{
    return {map.value(QStringLiteral("id")).toInt(), map.value(QStringLiteral("name")).toString(),
            map.value(QStringLiteral("autoAdvance")).toBool()};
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

} // namespace take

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

QVariantList overlaysToList(const RundownOverlays &overlays)
{
    QVariantList list;
    for (const InputId input : overlays)
        list.append(input);
    return list;
}

// Lista mais curta ou com lixo: o canal que falta fica vazio.
RundownOverlays overlaysFromList(const QVariantList &list)
{
    RundownOverlays overlays = NoRundownOverlays;
    for (int channel = 0; channel < RundownOverlayChannels && channel < list.size(); ++channel) {
        bool ok = false;
        const int input = list.at(channel).toInt(&ok);
        overlays[channel] = ok ? input : NoInput;
    }
    return overlays;
}

// Hora marcada fora do dia: sem hora marcada (presets antigos não têm a chave).
int minuteFromMap(const QVariantMap &map, const QString &key)
{
    const int minute = map.value(key, NoFixedMinute).toInt();
    return minute >= 0 && minute < Rundown::MinutesPerDay ? minute : NoFixedMinute;
}

void insertMinute(QVariantMap &map, const QString &key, int minute)
{
    if (minute != NoFixedMinute)
        map.insert(key, minute);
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
    insertMinute(map, QStringLiteral("fixedMinute"), item.fixedMinute);
    if (item.airLimitMs > 0)
        map.insert(QStringLiteral("airLimitMs"), item.airLimitMs);
    if (item.hasOverlays())
        map.insert(QStringLiteral("overlays"), overlaysToList(item.overlays));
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
    item.fixedMinute = minuteFromMap(map, QStringLiteral("fixedMinute"));
    item.airLimitMs = std::clamp(map.value(QStringLiteral("airLimitMs")).toInt(), 0, Rundown::MaxDurationMs);
    item.overlays = overlaysFromList(map.value(QStringLiteral("overlays")).toList());
    return item;
}

QVariantMap blockToMap(const RundownBlock &block)
{
    QVariantMap map{
        {QStringLiteral("id"), block.id},
        {QStringLiteral("name"), block.name},
        {QStringLiteral("autoAdvance"), block.autoAdvance},
    };
    insertMinute(map, QStringLiteral("fixedMinute"), block.fixedMinute);
    insertMinute(map, QStringLiteral("endMinute"), block.endMinute);
    return map;
}

RundownBlock blockFromMap(const QVariantMap &map)
{
    return {map.value(QStringLiteral("id")).toInt(), map.value(QStringLiteral("name")).toString(),
            map.value(QStringLiteral("autoAdvance")).toBool(), minuteFromMap(map, QStringLiteral("fixedMinute")),
            minuteFromMap(map, QStringLiteral("endMinute"))};
}

} // namespace

bool RundownItem::hasOverlays() const
{
    return std::any_of(overlays.cbegin(), overlays.cend(), [](InputId overlayId) { return overlayId != NoInput; });
}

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

std::pair<int, int> Rundown::blockRange(RundownBlockId id) const
{
    int first = -1;
    int last = -1;
    for (int index = 0; index < items.size(); ++index) {
        if (items.at(index).block != id)
            continue;
        if (first < 0)
            first = index;
        last = index;
    }
    return {first, last};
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

#include "RundownTimeline.h"

namespace fourclip::RundownTimeline {

namespace {

// Distância da hora de início do roteiro até a hora marcada; antes do início: no dia seguinte.
qint64 offsetFromStart(const Rundown &rundown, int fixedMinute)
{
    const int minutes = (fixedMinute - rundown.startMinute + Rundown::MinutesPerDay) % Rundown::MinutesPerDay;
    return minutes * MsPerMinute;
}

// Bloco que começa ou termina na posição `index` (o vizinho do lado `step` é de outro bloco).
const RundownBlock *blockEdgeAt(const Rundown &rundown, int index, int step)
{
    const RundownBlockId id = rundown.blockAt(index);
    if (id == NoBlock || rundown.blockAt(index + step) == id)
        return nullptr;
    return rundown.block(id);
}

bool within(qint64 point, qint64 fromMs, qint64 toMs)
{
    if (fromMs <= toMs)
        return point > fromMs && point <= toMs;
    return point > fromMs || point <= toMs;
}

bool minuteWithin(int minute, qint64 fromMs, qint64 toMs)
{
    return minute != NoFixedMinute && within(minute * MsPerMinute, fromMs, toMs);
}

// Prende `elapsed` à hora marcada do item (ou do bloco que começa nele) e anota o atraso.
void anchorStart(const Rundown &rundown, int index, qint64 &elapsed, Plan &result)
{
    const RundownItem &item = rundown.items.at(index);
    const RundownBlock *block = blockEdgeAt(rundown, index, -1);
    const int fixed = item.fixedMinute != NoFixedMinute ? item.fixedMinute : (block ? block->fixedMinute : NoFixedMinute);
    if (fixed == NoFixedMinute)
        return;
    const qint64 anchor = offsetFromStart(rundown, fixed);
    if (elapsed > anchor && item.fixedMinute != NoFixedMinute)
        result.lateItems.insert(item.id);
    else if (elapsed > anchor)
        result.lateBlocks.insert(block->id);
    elapsed = anchor;
}

void anchorEnd(const Rundown &rundown, int index, qint64 &elapsed, Plan &result)
{
    const RundownBlock *block = blockEdgeAt(rundown, index, +1);
    if (!block || block->endMinute == NoFixedMinute)
        return;
    const qint64 anchor = offsetFromStart(rundown, block->endMinute);
    if (elapsed > anchor)
        result.overrunBlocks.insert(block->id);
    elapsed = anchor;
}

} // namespace

Plan plan(const Rundown &rundown, const QList<int> &durationsMs)
{
    Plan result;
    qint64 elapsed = 0;
    for (int index = 0; index < rundown.items.size(); ++index) {
        anchorStart(rundown, index, elapsed, result);
        result.startsMs.append(elapsed);
        elapsed += durationsMs.value(index);
        anchorEnd(rundown, index, elapsed, result);
    }
    return result;
}

QList<RundownBlockId> dueBlocks(const Rundown &rundown, qint64 fromMs, qint64 toMs)
{
    QList<RundownBlockId> due;
    for (const RundownBlock &block : rundown.blocks) {
        if (minuteWithin(block.fixedMinute, fromMs, toMs))
            due.append(block.id);
    }
    return due;
}

QList<RundownBlockId> dueBlockEnds(const Rundown &rundown, qint64 fromMs, qint64 toMs)
{
    QList<RundownBlockId> due;
    for (const RundownBlock &block : rundown.blocks) {
        if (minuteWithin(block.endMinute, fromMs, toMs))
            due.append(block.id);
    }
    return due;
}

QList<RundownItemId> dueItems(const Rundown &rundown, qint64 fromMs, qint64 toMs)
{
    QList<RundownItemId> due;
    for (const RundownItem &item : rundown.items) {
        if (minuteWithin(item.fixedMinute, fromMs, toMs))
            due.append(item.id);
    }
    return due;
}

} // namespace fourclip::RundownTimeline

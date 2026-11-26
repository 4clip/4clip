#include "RundownTimeline.h"

namespace fourclip::RundownTimeline {

namespace {

// Distância da hora de início do roteiro até a hora marcada; antes do início: no dia seguinte.
qint64 offsetFromStart(const Rundown &rundown, int fixedMinute)
{
    const int minutes = (fixedMinute - rundown.startMinute + Rundown::MinutesPerDay) % Rundown::MinutesPerDay;
    return minutes * MsPerMinute;
}

// Hora marcada do bloco que começa na posição `index`; NoFixedMinute se não começa ali.
int fixedMinuteStartingAt(const Rundown &rundown, int index)
{
    const RundownBlockId id = rundown.blockAt(index);
    if (id == NoBlock || rundown.blockAt(index - 1) == id)
        return NoFixedMinute;
    const RundownBlock *block = rundown.block(id);
    return block ? block->fixedMinute : NoFixedMinute;
}

bool within(qint64 point, qint64 fromMs, qint64 toMs)
{
    if (fromMs <= toMs)
        return point > fromMs && point <= toMs;
    return point > fromMs || point <= toMs;
}

} // namespace

Plan plan(const Rundown &rundown, const QList<int> &durationsMs)
{
    Plan result;
    qint64 elapsed = 0;
    for (int index = 0; index < rundown.items.size(); ++index) {
        const int fixed = fixedMinuteStartingAt(rundown, index);
        if (fixed != NoFixedMinute) {
            const qint64 anchor = offsetFromStart(rundown, fixed);
            if (elapsed > anchor)
                result.lateBlocks.insert(rundown.blockAt(index));
            elapsed = anchor;
        }
        result.startsMs.append(elapsed);
        elapsed += durationsMs.value(index);
    }
    return result;
}

QList<RundownBlockId> dueBlocks(const Rundown &rundown, qint64 fromMs, qint64 toMs)
{
    QList<RundownBlockId> due;
    for (const RundownBlock &block : rundown.blocks) {
        if (block.fixedMinute != NoFixedMinute && within(block.fixedMinute * MsPerMinute, fromMs, toMs))
            due.append(block.id);
    }
    return due;
}

} // namespace fourclip::RundownTimeline

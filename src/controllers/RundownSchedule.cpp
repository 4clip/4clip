#include "RundownSchedule.h"

#include "RundownTimeline.h"

#include <QTime>

namespace fourclip {

namespace {

qint64 localTimeMs()
{
    return QTime::currentTime().msecsSinceStartOfDay();
}

} // namespace

RundownSchedule::RundownSchedule(const Rundown &rundown, QObject *parent)
    : QObject(parent)
    , m_rundown(rundown)
{
    setNow(localTimeMs);
    m_timer.setInterval(TickMs);
    connect(&m_timer, &QTimer::timeout, this, &RundownSchedule::check);
    m_timer.start();
}

void RundownSchedule::setNow(Now now)
{
    m_now = std::move(now);
    m_lastMs = m_now();
}

void RundownSchedule::check()
{
    const qint64 now = m_now();
    const qint64 elapsed = (now - m_lastMs + RundownTimeline::MsPerDay) % RundownTimeline::MsPerDay;
    const qint64 from = m_lastMs;
    m_lastMs = now;
    if (elapsed == 0 || elapsed > MaxCatchUpMs)
        return;
    // Fim de bloco antes do início de outro: na mesma hora, o bloco marcado é quem fica no ar.
    for (const RundownBlockId block : RundownTimeline::dueBlockEnds(m_rundown, from, now))
        emit endDue(block);
    for (const RundownBlockId block : RundownTimeline::dueBlocks(m_rundown, from, now))
        emit due(block);
    for (const RundownItemId item : RundownTimeline::dueItems(m_rundown, from, now))
        emit itemDue(item);
}

} // namespace fourclip

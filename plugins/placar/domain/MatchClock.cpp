#include "MatchClock.h"

namespace fourclip::placar {

MatchClock MatchClock::paused(qint64 elapsedMs)
{
    MatchClock clock;
    clock.m_elapsedMs = qMax<qint64>(0, elapsedMs);
    return clock;
}

void MatchClock::start(qint64 nowMs)
{
    if (m_running)
        return;
    m_startedAtMs = nowMs;
    m_running = true;
}

void MatchClock::pause(qint64 nowMs)
{
    if (!m_running)
        return;
    m_elapsedMs = elapsed(nowMs);
    m_running = false;
}

qint64 MatchClock::elapsed(qint64 nowMs) const
{
    if (!m_running)
        return m_elapsedMs;
    return m_elapsedMs + qMax<qint64>(0, nowMs - m_startedAtMs);
}

void MatchClock::set(qint64 elapsedMs, qint64 nowMs)
{
    m_elapsedMs = qMax<qint64>(0, elapsedMs);
    m_startedAtMs = nowMs;
}

void MatchClock::adjust(qint64 deltaMs, qint64 nowMs)
{
    set(elapsed(nowMs) + deltaMs, nowMs);
}

} // namespace fourclip::placar

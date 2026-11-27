#include "PlaylistClock.h"

#include <algorithm>

namespace fourclip {

PlaylistClock::PlaylistClock(QObject *parent) : QObject(parent)
{
    m_timer.setSingleShot(true);
    m_timer.setTimerType(Qt::PreciseTimer);
    connect(&m_timer, &QTimer::timeout, this, &PlaylistClock::finished);
}

void PlaylistClock::start(int durationMs)
{
    m_totalMs = std::max(1, durationMs);
    m_pausedRemainingMs = -1;
    m_timer.start(m_totalMs);
}

void PlaylistClock::pause()
{
    if (!m_timer.isActive())
        return;
    m_pausedRemainingMs = m_timer.remainingTime();
    m_timer.stop();
}

void PlaylistClock::resume()
{
    if (!paused())
        return;
    m_timer.start(std::max(1, m_pausedRemainingMs));
    m_pausedRemainingMs = -1;
}

void PlaylistClock::stop()
{
    m_timer.stop();
    m_pausedRemainingMs = -1;
    m_totalMs = 0;
}

int PlaylistClock::remainingMs() const
{
    if (paused())
        return m_pausedRemainingMs;
    return m_timer.isActive() ? m_timer.remainingTime() : 0;
}

double PlaylistClock::progress() const
{
    if (m_totalMs <= 0)
        return 0.0;
    return std::clamp(1.0 - double(remainingMs()) / m_totalMs, 0.0, 1.0);
}

} // namespace fourclip

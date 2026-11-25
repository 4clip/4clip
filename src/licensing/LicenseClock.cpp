#include "LicenseClock.h"

namespace fourclip {

namespace {

constexpr qint64 ClockToleranceSecs = 3600;

} // namespace

LicenseClock::LicenseClock(Source system) : m_system(std::move(system)) {}

QDateTime LicenseClock::now() const
{
    const QDateTime system = m_system();
    return m_highWater.isValid() && m_highWater > system ? m_highWater : system;
}

bool LicenseClock::systemClockBehind() const
{
    return m_highWater.isValid() && m_system().secsTo(m_highWater) > ClockToleranceSecs;
}

void LicenseClock::observe(const QDateTime &time)
{
    if (time.isValid() && (!m_highWater.isValid() || time > m_highWater))
        m_highWater = time;
}

} // namespace fourclip

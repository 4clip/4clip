#include "BandwidthLimiter.h"

#include <algorithm>
#include <cmath>
#include <utility>

namespace fourclip {

namespace {

constexpr double MsPerSecond = 1000.0;

} // namespace

BandwidthLimiter::BandwidthLimiter(MonotonicClock clock)
    : m_clock(std::move(clock))
    , m_lastMs(m_clock())
{ }

void BandwidthLimiter::setBytesPerSecond(qint64 rate)
{
    m_rate = std::max<qint64>(0, rate);
    m_tokens = static_cast<double>(m_rate);
    m_lastMs = m_clock();
}

qint64 BandwidthLimiter::reserve(qint64 bytes)
{
    if (m_rate <= 0)
        return 0;
    refill();
    m_tokens -= static_cast<double>(std::max<qint64>(0, bytes));
    if (m_tokens >= 0.0)
        return 0;
    return static_cast<qint64>(std::ceil(-m_tokens * MsPerSecond / static_cast<double>(m_rate)));
}

void BandwidthLimiter::refill()
{
    const qint64 now = m_clock();
    const double earned = static_cast<double>(now - m_lastMs) * static_cast<double>(m_rate) / MsPerSecond;
    m_tokens = std::min(m_tokens + earned, static_cast<double>(m_rate));
    m_lastMs = now;
}

} // namespace fourclip

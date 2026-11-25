#include "PerformanceAlarm.h"

namespace fourclip {

bool PerformanceAlarm::add(const PerformanceSample &sample)
{
    const bool bad = isBad(sample);
    m_lastLagged = sample.laggedFrames;
    if (!bad) {
        m_badStreak = 0;
        if (++m_goodStreak >= GoodSamplesToRearm)
            m_armed = true;
        return false;
    }
    m_goodStreak = 0;
    if (++m_badStreak < BadSamplesToWarn || !m_armed)
        return false;
    m_armed = false;
    return true;
}

void PerformanceAlarm::ignore(const PerformanceSample &sample)
{
    m_lastLagged = sample.laggedFrames;
    m_badStreak = 0;
}

bool PerformanceAlarm::isBad(const PerformanceSample &sample) const
{
    const bool lagging = m_lastLagged >= 0 && sample.laggedFrames > m_lastLagged;
    return sample.cpuPercent >= CpuLimitPercent || lagging;
}

} // namespace fourclip

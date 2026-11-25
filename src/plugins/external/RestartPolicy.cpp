#include "RestartPolicy.h"

#include <chrono>
#include <utility>

namespace fourclip {

RestartPolicy::RestartPolicy(Clock clock)
    : m_clock(std::move(clock))
{
}

bool RestartPolicy::crashed()
{
    const qint64 now = m_clock();
    forgetOldCrashes(now);
    m_crashes.append(now);
    return m_crashes.size() <= MaxRestarts;
}

int RestartPolicy::recentRestarts() const
{
    return static_cast<int>(qMin<qsizetype>(m_crashes.size(), MaxRestarts));
}

void RestartPolicy::reset()
{
    m_crashes.clear();
}

RestartPolicy::Clock RestartPolicy::steadyClock()
{
    return [] {
        using namespace std::chrono;
        return static_cast<qint64>(duration_cast<milliseconds>(steady_clock::now().time_since_epoch()).count());
    };
}

void RestartPolicy::forgetOldCrashes(qint64 now)
{
    while (!m_crashes.isEmpty() && now - m_crashes.first() >= WindowMs)
        m_crashes.removeFirst();
}

} // namespace fourclip

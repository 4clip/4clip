#include "StallTally.h"

#include <algorithm>

namespace fourclip {

void StallTally::add(qint64 lateMs)
{
    if (lateMs < StallMs)
        return;
    m_current.longestMs = std::max(m_current.longestMs, lateMs);
    ++m_current.stalls;
}

std::optional<StallTally::Report> StallTally::take()
{
    const Report report = m_current;
    m_current = {};
    if (report.stalls == 0)
        return std::nullopt;
    return report;
}

} // namespace fourclip

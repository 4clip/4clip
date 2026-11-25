#include "TBar.h"

#include <algorithm>

namespace fourclip {

double TBar::positionFor(double handle) const
{
    const double clamped = std::clamp(handle, 0.0, 1.0);
    return m_atBottom ? 1.0 - clamped : clamped;
}

double TBar::handleFor(double position) const
{
    const double clamped = std::clamp(position, 0.0, 1.0);
    return m_atBottom ? 1.0 - clamped : clamped;
}

TBar::Release TBar::release(double position)
{
    if (position >= CompleteAt)
        return Release::Complete;
    if (position <= CancelAt)
        return Release::Cancel;
    return Release::Hold;
}

} // namespace fourclip

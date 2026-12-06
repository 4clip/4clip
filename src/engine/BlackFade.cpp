#include "BlackFade.h"

#include <algorithm>

namespace fourclip {

namespace {

// QEasingCurve::InOutQuad: começa e termina devagar.
double inOutQuad(double progress)
{
    if (progress < 0.5)
        return 2.0 * progress * progress;
    const double rest = -2.0 * progress + 2.0;
    return 1.0 - rest * rest / 2.0;
}

} // namespace

void BlackFade::fadeTo(double target)
{
    m_from = level();
    m_to = std::clamp(target, 0.0, 1.0);
    m_elapsedMs = 0.0;
}

void BlackFade::advance(double elapsedMs)
{
    m_elapsedMs = std::min(DurationMs, m_elapsedMs + std::max(0.0, elapsedMs));
}

double BlackFade::level() const
{
    const double progress = std::clamp(m_elapsedMs / DurationMs, 0.0, 1.0);
    return m_from + (m_to - m_from) * inOutQuad(progress);
}

} // namespace fourclip

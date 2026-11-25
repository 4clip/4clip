#include "MatchHistory.h"

namespace fourclip::placar {

void MatchHistory::record(const Match &before, UndoClock clock, qint64 nowMs)
{
    m_steps.append(Step {before, clock, nowMs});
    while (m_steps.size() > MaxSteps)
        m_steps.removeFirst();
}

bool MatchHistory::undo(Match &match)
{
    if (m_steps.isEmpty())
        return false;
    const Step step = m_steps.takeLast();
    Match restored = step.match;
    if (step.clock == UndoClock::Keep)
        restored.replaceClock(match.clock());
    else
        restored.replaceClock(MatchClock::paused(step.match.clock().elapsed(step.recordedAtMs)));
    restored.setRevision(match.revision()); // a revisão só cresce: quem grava soma 1 depois
    match = restored;
    return true;
}

} // namespace fourclip::placar

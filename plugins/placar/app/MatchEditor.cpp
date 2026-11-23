#include "MatchEditor.h"

#include <utility>

namespace take::placar {

MatchEditor::MatchEditor(ClockSource clock)
    : m_clock(std::move(clock))
{
    Q_ASSERT(m_clock.monotonicMs && m_clock.wallMs);
}

void MatchEditor::load(const Match &game)
{
    m_match = game;
    m_history.clear();
}

// Grava a foto de antes só se a operação mudou o jogo.
template<typename Operation>
Change MatchEditor::edit(Change change, UndoClock clock, Operation operation)
{
    const qint64 now = nowMs();
    const Match before = m_match;
    if (!operation(m_match, now))
        return Change::None;
    m_history.record(before, clock, now);
    return change;
}

Change MatchEditor::addPoints(Side side, int delta)
{
    return edit(Change::Points, UndoClock::Keep, [&](Match &game, qint64) { return game.addPoints(side, delta); });
}

Change MatchEditor::setPoints(Side side, int value)
{
    return edit(Change::Points, UndoClock::Keep, [&](Match &game, qint64) { return game.setPoints(side, value); });
}

Change MatchEditor::toggleClock()
{
    return m_match.toggleClock(nowMs()) ? Change::ClockRun : Change::None;
}

Change MatchEditor::startClock()
{
    return m_match.startClock(nowMs()) ? Change::ClockRun : Change::None;
}

Change MatchEditor::pauseClock()
{
    return m_match.pauseClock(nowMs()) ? Change::ClockRun : Change::None;
}

Change MatchEditor::setClock(qint64 displayedMs)
{
    return edit(Change::ClockSet, UndoClock::Restore,
                [&](Match &game, qint64 now) { return game.setClock(displayedMs, now); });
}

Change MatchEditor::adjustClock(qint64 deltaMs)
{
    return edit(Change::ClockSet, UndoClock::Restore,
                [&](Match &game, qint64 now) { return game.adjustClock(deltaMs, now); });
}

Change MatchEditor::addAdded(int delta)
{
    return edit(Change::Added, UndoClock::Keep, [&](Match &game, qint64) { return game.addAddedMinutes(delta); });
}

Change MatchEditor::setAdded(int minutes)
{
    return edit(Change::Added, UndoClock::Keep, [&](Match &game, qint64) { return game.setAddedMinutes(minutes); });
}

Change MatchEditor::nextPeriod()
{
    return edit(Change::Period, UndoClock::Restore, [](Match &game, qint64) { return game.nextPeriod(); });
}

Change MatchEditor::previousPeriod()
{
    return edit(Change::Period, UndoClock::Restore, [](Match &game, qint64) { return game.previousPeriod(); });
}

Change MatchEditor::goToPeriod(int index)
{
    return edit(Change::Period, UndoClock::Restore, [&](Match &game, qint64) { return game.goToPeriod(index); });
}

Change MatchEditor::setTeam(Side side, const Team &team)
{
    return edit(Change::Teams, UndoClock::Keep, [&](Match &game, qint64) { return game.setTeam(side, team); });
}

Change MatchEditor::changeSetup(const GameSetup &setup)
{
    return edit(Change::Reset, UndoClock::Restore, [&](Match &game, qint64) {
        game.changeSetup(setup);
        return true;
    });
}

Change MatchEditor::reset()
{
    return edit(Change::Reset, UndoClock::Restore, [](Match &game, qint64) {
        game.reset();
        return true;
    });
}

Change MatchEditor::undo()
{
    return m_history.undo(m_match) ? Change::Undo : Change::None;
}

Change MatchEditor::settle()
{
    return m_match.settle(nowMs()) ? Change::ClockRun : Change::None;
}

} // namespace take::placar

#include "Match.h"

#include "MatchMap.h"
#include "MatchPeriods.h"
#include "TeamColors.h"

#include <QUuid>

#include <limits>

namespace fourclip::placar {

Match::Match(GameSetup setup, Teams teams)
    : m_uid(QUuid::createUuid().toString(QUuid::WithoutBraces))
    , m_setup(setup.normalized())
    , m_rules(SportRules::of(m_setup))
    , m_teams {normalizedTeam(teams.at(0), Side::Home), normalizedTeam(teams.at(1), Side::Away)}
{
}

bool Match::addPoints(Side side, int delta)
{
    if (delta == 0 || isOver())
        return false;
    const qint64 value = qint64(pointsOf(side)) + delta; // sem estouro de int com delta enorme
    if (value < 0 || value > MaxPoints)
        return false;
    return setPoints(side, int(value));
}

bool Match::setPoints(Side side, int value)
{
    if (isOver() || value < 0 || value > MaxPoints)
        return false;
    int &points = pointsOf(side);
    if (points == value)
        return false;
    points = value;
    return true;
}

bool Match::nextPeriod()
{
    if (isOver())
        return false;
    if (m_rules.usesSets)
        return closeSet();
    const int next = MatchPeriods::next(m_rules.periods, m_periodIndex);
    if (next < 0)
        return false;
    enterPeriod(next);
    return true;
}

bool Match::previousPeriod()
{
    if (m_rules.usesSets)
        return reopenSet();
    const int previous = MatchPeriods::previous(m_rules.periods, m_periodIndex);
    if (previous < 0)
        return false;
    enterPeriod(previous);
    return true;
}

bool Match::canGoNext() const
{
    if (isOver())
        return false;
    if (m_rules.usesSets)
        return m_scores.at(0).points != m_scores.at(1).points;
    return MatchPeriods::next(m_rules.periods, m_periodIndex) >= 0;
}

bool Match::canGoBack() const
{
    if (m_rules.usesSets)
        return !m_setScores.isEmpty();
    return MatchPeriods::previous(m_rules.periods, m_periodIndex) >= 0;
}

bool Match::goToPeriod(int index)
{
    if (index < 0 || index >= m_rules.periods.size() || index == m_periodIndex)
        return false;
    enterPeriod(index);
    return true;
}

bool Match::toggleClock(qint64 nowMs)
{
    return m_clock.running() ? pauseClock(nowMs) : startClock(nowMs);
}

bool Match::startClock(qint64 nowMs)
{
    if (!periodHasClock() || m_clock.running())
        return false;
    if (m_setup.direction == ClockDirection::Down && clockDisplayMs(nowMs) <= 0)
        return false; // regressivo já em 0:00
    m_clock.start(nowMs);
    return true;
}

bool Match::pauseClock(qint64 nowMs)
{
    if (!m_clock.running())
        return false;
    m_clock.pause(nowMs);
    return true;
}

bool Match::setClock(qint64 displayedMs, qint64 nowMs)
{
    if (!periodHasClock() || displayedMs < 0)
        return false;
    const Period current = period();
    const bool down = m_setup.direction == ClockDirection::Down;
    if (down ? displayedMs > current.lengthMs : displayedMs < current.startMs)
        return false;
    m_clock.set(down ? current.lengthMs - displayedMs : displayedMs - current.startMs, nowMs);
    return true;
}

bool Match::adjustClock(qint64 deltaMs, qint64 nowMs)
{
    if (!periodHasClock() || deltaMs == 0)
        return false;
    // Os ajustes param nos limites do período (0:00 e o começo dele, ou a duração no regressivo).
    const Period current = period();
    const bool down = m_setup.direction == ClockDirection::Down;
    const qint64 low = down ? 0 : current.startMs;
    const qint64 high = down ? current.lengthMs : std::numeric_limits<qint64>::max();
    return setClock(qBound<qint64>(low, clockDisplayMs(nowMs) + deltaMs, high), nowMs);
}

bool Match::addAddedMinutes(int delta)
{
    return setAddedMinutes(m_added + delta);
}

bool Match::setAddedMinutes(int minutes)
{
    if (!allowsAddedTimeNow() || minutes < 0 || minutes > MaxAddedMinutes || minutes == m_added)
        return false;
    m_added = minutes;
    return true;
}

bool Match::setTeam(Side side, const Team &team)
{
    const Team normalized = normalizedTeam(team, side);
    Team &current = m_teams.at(sideIndex(side));
    if (current == normalized)
        return false;
    current = normalized;
    return true;
}

bool Match::changeSetup(const GameSetup &setup)
{
    const GameSetup chosen = setup.normalized();
    if (chosen == m_setup)
        return false;
    m_setup = chosen;
    m_rules = SportRules::of(m_setup);
    reset();
    return true;
}

void Match::reset()
{
    m_scores = {};
    m_setScores.clear();
    enterPeriod(0);
}

bool Match::settle(qint64 nowMs)
{
    if (!m_clock.running() || m_setup.direction != ClockDirection::Down)
        return false;
    const qint64 length = period().lengthMs;
    if (m_clock.elapsed(nowMs) < length)
        return false;
    m_clock.pause(nowMs);
    m_clock.set(length, nowMs);
    return true;
}

int Match::pointsInPlay(Side side) const
{
    const TeamScore &teamScore = m_scores.at(sideIndex(side));
    return period().kind == PeriodKind::Shootout ? teamScore.shootout : teamScore.points;
}

bool Match::hasStarted(qint64 nowMs) const
{
    for (const TeamScore &teamScore : m_scores) {
        if (teamScore != TeamScore {})
            return true;
    }
    return !m_setScores.isEmpty() || m_periodIndex > 0 || m_added > 0 || m_clock.elapsed(nowMs) > 0;
}

qint64 Match::clockDisplayMs(qint64 nowMs) const
{
    const Period current = period();
    const qint64 elapsed = m_clock.elapsed(nowMs);
    if (m_setup.direction == ClockDirection::Down)
        return qMax<qint64>(0, current.lengthMs - elapsed);
    return current.startMs + elapsed;
}

QVariantMap Match::toMap(qint64 nowMs, qint64 wallMs) const
{
    return MatchMap::toMap(*this, nowMs, wallMs);
}

Match Match::fromMap(const QVariantMap &map)
{
    return MatchMap::fromMap(map);
}

int &Match::pointsOf(Side side)
{
    TeamScore &teamScore = m_scores.at(sideIndex(side));
    return period().kind == PeriodKind::Shootout ? teamScore.shootout : teamScore.points;
}

// Trocar de período pausa o relógio, leva-o ao começo do período novo e zera os acréscimos.
void Match::enterPeriod(int index)
{
    m_periodIndex = index;
    m_clock = MatchClock {};
    m_added = 0;
}

bool Match::closeSet()
{
    const int home = m_scores.at(0).points;
    const int away = m_scores.at(1).points;
    if (home == away)
        return false;
    TeamScore &winner = m_scores.at(home > away ? 0 : 1);
    m_setScores.append(SetScore {home, away});
    ++winner.sets;
    m_scores.at(0).points = 0;
    m_scores.at(1).points = 0;
    const bool decided = winner.sets >= m_setup.bestOf / 2 + 1;
    const int next = decided ? MatchPeriods::endIndex(m_rules.periods) : m_periodIndex + 1;
    enterPeriod(qMin(next, MatchPeriods::endIndex(m_rules.periods)));
    return true;
}

// Desfaz o fechamento do último set: os pontos dele voltam e o set deixa de contar.
bool Match::reopenSet()
{
    if (m_setScores.isEmpty())
        return false;
    const SetScore last = m_setScores.takeLast();
    TeamScore &winner = m_scores.at(last.home > last.away ? 0 : 1);
    winner.sets = qMax(0, winner.sets - 1);
    m_scores.at(0).points = last.home;
    m_scores.at(1).points = last.away;
    enterPeriod(int(m_setScores.size()));
    return true;
}

Team Match::normalizedTeam(const Team &team, Side side)
{
    Team value = team;
    value.name = team.name.trimmed();
    value.shortName = team.shortName.trimmed().toUpper().left(MaxShortNameLength);
    if (!value.color.isValid())
        value.color = TeamColors::defaultFor(side);
    return value;
}

} // namespace fourclip::placar

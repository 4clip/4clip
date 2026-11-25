#include "ScoreboardView.h"

#include "Match.h"

namespace fourclip::placar {

namespace {

TeamView teamView(const Match &match, Side side)
{
    const Team &team = match.team(side);
    return TeamView {team.name, team.shortName, team.color, match.score(side)};
}

bool hasShootout(const Match &match)
{
    return match.period().kind == PeriodKind::Shootout || match.score(Side::Home).shootout > 0
        || match.score(Side::Away).shootout > 0;
}

} // namespace

ScoreboardView ScoreboardView::of(const Match &match, qint64 nowMs)
{
    ScoreboardView view;
    view.teams = {teamView(match, Side::Home), teamView(match, Side::Away)};
    view.clockMs = match.clockDisplayMs(nowMs);
    view.clockVisible = match.periodHasClock();
    view.running = match.clock().running();
    view.direction = match.setup().direction;
    view.added = match.allowsAddedTimeNow() ? match.addedMinutes() : 0;
    view.usesSets = match.rules().usesSets;
    view.showsShootout = hasShootout(match);
    view.setScores = match.setScores();
    return view;
}

} // namespace fourclip::placar

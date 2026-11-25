#include "ScoreboardState.h"

#include "InputBinding.h"

namespace fourclip::placar::ScoreboardState {

namespace {

QVariantMap teamMap(const TeamView &team)
{
    return {
        {QStringLiteral("name"), team.name},
        {QStringLiteral("short"), team.shortName},
        {QStringLiteral("color"), team.color.name(QColor::HexRgb).toUpper()},
        {QStringLiteral("points"), team.score.points},
        {QStringLiteral("sets"), team.score.sets},
        {QStringLiteral("shootout"), team.score.shootout},
    };
}

QVariantMap periodMap(const Match &match, const ScoreboardView &view)
{
    return {
        {QStringLiteral("index"), match.periodIndex()},
        {QStringLiteral("kind"), periodKindKey(match.period().kind)},
        {QStringLiteral("label"), view.periodLabel},
        {QStringLiteral("short"), view.periodShort},
    };
}

QVariantMap clockMap(const ScoreboardView &view, qint64 wallMs)
{
    return {
        {QStringLiteral("visible"), view.clockVisible},
        {QStringLiteral("running"), view.running},
        {QStringLiteral("direction"), SportKeys::directionKey(view.direction)},
        {QStringLiteral("ms"), view.clockMs},
        {QStringLiteral("at"), wallMs},
    };
}

QVariantList setsList(const QList<SetScore> &sets)
{
    QVariantList list;
    for (const SetScore &set : sets)
        list.append(QVariant(QVariantList {set.home, set.away}));
    return list;
}

} // namespace

QVariantMap of(const Source &source)
{
    if (source.input == NoInput || !source.match || !source.view)
        return {};
    const Match &match = *source.match;
    const ScoreboardView &view = *source.view;
    return {
        {QStringLiteral("input"), source.input},
        {QStringLiteral("match"), InputBinding::MainMatch},
        {QStringLiteral("sport"), SportKeys::key(match.setup().sport)},
        {QStringLiteral("period"), periodMap(match, view)},
        {QStringLiteral("clock"), clockMap(view, source.wallMs)},
        {QStringLiteral("added"), view.added},
        {QStringLiteral("home"), teamMap(view.team(Side::Home))},
        {QStringLiteral("away"), teamMap(view.team(Side::Away))},
        {QStringLiteral("sets"), setsList(view.setScores)},
        {QStringLiteral("revision"), match.revision()},
    };
}

} // namespace fourclip::placar::ScoreboardState

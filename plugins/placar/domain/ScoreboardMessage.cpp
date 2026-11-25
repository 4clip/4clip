#include "ScoreboardMessage.h"

#include <QJsonArray>

namespace fourclip::placar::ScoreboardMessage {

namespace {

QJsonObject teamObject(const TeamView &team)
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

QJsonObject clockObject(const ScoreboardView &view)
{
    return {
        {QStringLiteral("visible"), view.clockVisible},
        {QStringLiteral("running"), view.running},
        {QStringLiteral("direction"), SportKeys::directionKey(view.direction)},
        {QStringLiteral("ms"), view.clockMs},
        {QStringLiteral("at"), view.clockAtMs},
    };
}

QJsonArray setsArray(const QList<SetScore> &sets)
{
    QJsonArray array;
    for (const SetScore &set : sets)
        array.append(QJsonArray {set.home, set.away});
    return array;
}

} // namespace

QJsonObject state(const ScoreboardView &view, const ScoreboardLook &look)
{
    return {
        {QStringLiteral("type"), QStringLiteral("state")},
        {QStringLiteral("layout"), ScoreboardLook::layoutKey(look.layout)},
        {QStringLiteral("corner"), ScoreboardLook::cornerKey(look.corner)},
        {QStringLiteral("period"),
         QJsonObject {{QStringLiteral("label"), view.periodLabel}, {QStringLiteral("short"), view.periodShort}}},
        {QStringLiteral("clock"), clockObject(view)},
        {QStringLiteral("added"), view.added},
        {QStringLiteral("home"), teamObject(view.team(Side::Home))},
        {QStringLiteral("away"), teamObject(view.team(Side::Away))},
        {QStringLiteral("usesSets"), view.usesSets},
        {QStringLiteral("showsShootout"), view.showsShootout},
        {QStringLiteral("sets"), setsArray(view.setScores)},
    };
}

} // namespace fourclip::placar::ScoreboardMessage

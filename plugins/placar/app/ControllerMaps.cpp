#include "ControllerMaps.h"

#include "PeriodTexts.h"
#include "PlacarTexts.h"
#include "TeamColors.h"

namespace fourclip::placar::ControllerMaps {

namespace {

QString hex(const QColor &color)
{
    return color.name(QColor::HexRgb).toUpper();
}

QVariantMap teamIdentity(const Team &team)
{
    return {{QStringLiteral("name"), team.name},
            {QStringLiteral("short"), team.shortName},
            {QStringLiteral("color"), hex(team.color)}};
}

} // namespace

QVariantMap team(const ScoreboardView &view, Side side)
{
    const TeamView &shown = view.team(side);
    QVariantMap map = teamIdentity(Team {shown.name, shown.shortName, shown.color});
    map.insert(QStringLiteral("points"), shown.score.points);
    map.insert(QStringLiteral("sets"), shown.score.sets);
    map.insert(QStringLiteral("shootout"), shown.score.shootout);
    return map;
}

QVariantMap setupLimits()
{
    QVariantList periodOptions;
    for (int periods = GameSetup::MinPeriods; periods <= GameSetup::MaxPeriods; ++periods)
        periodOptions.append(periods);
    return {{QStringLiteral("minMinutes"), GameSetup::MinPeriodMinutes},
            {QStringLiteral("maxMinutes"), GameSetup::MaxPeriodMinutes},
            {QStringLiteral("bestOfOptions"), QVariantList {GameSetup::ShortBestOf, GameSetup::LongBestOf}},
            {QStringLiteral("periodOptions"), periodOptions}};
}

QVariantMap setupFields(Sport sport)
{
    const GameSetup::Fields fields = GameSetup::fieldsFor(sport);
    return {{QStringLiteral("periodMinutes"), fields.periodMinutes},
            {QStringLiteral("direction"), fields.direction},
            {QStringLiteral("bestOf"), fields.bestOf},
            {QStringLiteral("periods"), fields.periods}};
}

QVariantList periods(const Match &match)
{
    QVariantList list;
    const QList<Period> &all = match.rules().periods;
    for (qsizetype index = 0; index < all.size(); ++index) {
        list.append(QVariantMap {{QStringLiteral("index"), int(index)},
                                 {QStringLiteral("label"), PeriodTexts::label(match.setup().sport, all.at(index))},
                                 {QStringLiteral("extra"), all.at(index).isOptional()}});
    }
    return list;
}

QVariantList setScores(const QList<SetScore> &sets)
{
    QVariantList list;
    for (const SetScore &set : sets)
        list.append(QVariant(QVariantList {set.home, set.away}));
    return list;
}

QVariantList sportOptions()
{
    QVariantList list;
    for (Sport sport : SportKeys::all()) {
        list.append(QVariantMap {{QStringLiteral("key"), SportKeys::key(sport)},
                                 {QStringLiteral("label"), PlacarTexts::sportName(sport)},
                                 {QStringLiteral("hint"), PlacarTexts::sportHint(sport)}});
    }
    return list;
}

QVariantList teamColors()
{
    QVariantList list;
    for (const TeamColor &color : TeamColors::all()) {
        list.append(QVariantMap {{QStringLiteral("key"), color.key},
                                 {QStringLiteral("color"), hex(color.color)},
                                 {QStringLiteral("label"), PlacarTexts::colorLabel(color.key)}});
    }
    return list;
}

QVariantList pointButtons(const SportRules &rules)
{
    QVariantList list;
    for (int points : rules.pointButtons)
        list.append(points);
    return list;
}

QVariantMap draftInfo(const std::optional<ScoreboardView> &game)
{
    const auto identity = [&](Side side) {
        if (!game)
            return teamIdentity(PlacarTexts::defaultTeam(side));
        const TeamView &shown = game->team(side);
        return teamIdentity(Team {shown.name, shown.shortName, shown.color});
    };
    return {{QStringLiteral("hasMatch"), game.has_value()},
            {QStringLiteral("home"), identity(Side::Home)},
            {QStringLiteral("away"), identity(Side::Away)}};
}

} // namespace fourclip::placar::ControllerMaps

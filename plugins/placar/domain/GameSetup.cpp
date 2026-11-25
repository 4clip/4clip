#include "GameSetup.h"

#include "MapValues.h"
#include "SportRules.h"

namespace fourclip::placar {

GameSetup::Fields GameSetup::fieldsFor(Sport sport)
{
    const bool sets = SportRules::of(SportRules::defaultsFor(sport)).usesSets;
    return Fields {!sets, !sets, sets, sport == Sport::Other};
}

GameSetup GameSetup::normalized() const
{
    const GameSetup defaults = SportRules::defaultsFor(sport);
    GameSetup value = *this;
    if (periodMinutes < MinPeriodMinutes || periodMinutes > MaxPeriodMinutes)
        value.periodMinutes = defaults.periodMinutes;
    if (!isValidBestOf(bestOf))
        value.bestOf = defaults.bestOf;
    if (periods < MinPeriods || periods > MaxPeriods)
        value.periods = defaults.periods;
    return value;
}

QVariantMap GameSetup::toMap() const
{
    return {
        {QStringLiteral("sport"), SportKeys::key(sport)},
        {QStringLiteral("periodMinutes"), periodMinutes},
        {QStringLiteral("direction"), SportKeys::directionKey(direction)},
        {QStringLiteral("bestOf"), bestOf},
        {QStringLiteral("periods"), periods},
    };
}

GameSetup GameSetup::fromMap(const QVariantMap &map)
{
    const Sport chosen = SportKeys::sportOf(map.value(QStringLiteral("sport")).toString()).value_or(Sport::Football);
    GameSetup setup = SportRules::defaultsFor(chosen);
    setup.periodMinutes = MapValues::intIn(map.value(QStringLiteral("periodMinutes")), MinPeriodMinutes,
                                           MaxPeriodMinutes, setup.periodMinutes);
    setup.direction
        = SportKeys::directionOf(map.value(QStringLiteral("direction")).toString()).value_or(setup.direction);
    const int sets = MapValues::intIn(map.value(QStringLiteral("bestOf")), ShortBestOf, LongBestOf, setup.bestOf);
    setup.bestOf = isValidBestOf(sets) ? sets : setup.bestOf;
    setup.periods = MapValues::intIn(map.value(QStringLiteral("periods")), MinPeriods, MaxPeriods, setup.periods);
    return setup;
}

} // namespace fourclip::placar

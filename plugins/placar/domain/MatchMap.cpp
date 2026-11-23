#include "MatchMap.h"

#include "MapValues.h"

namespace take::placar {

namespace {

constexpr int MaxPoints = 9999;

QString key(const char *name)
{
    return QString::fromLatin1(name);
}

int countIn(const QVariantMap &map, const char *name)
{
    return MapValues::intIn(map.value(key(name)), 0, MaxPoints, 0);
}

} // namespace

QVariantMap MatchMap::toMap(const Match &match, qint64 nowMs, qint64 wallMs)
{
    const QVariantMap clock {
        {key("ms"), match.clockDisplayMs(nowMs)},
        {key("running"), match.clock().running()},
        {key("savedAt"), wallMs},
    };
    return {
        {key("version"), Version},
        {key("uid"), match.uid()},
        {key("revision"), match.revision()},
        {key("setup"), match.setup().toMap()},
        {key("home"), teamMap(match, Side::Home)},
        {key("away"), teamMap(match, Side::Away)},
        {key("period"), match.periodIndex()},
        {key("added"), match.addedMinutes()},
        {key("sets"), setsMap(match.setScores())},
        {key("clock"), clock},
    };
}

Match MatchMap::fromMap(const QVariantMap &map)
{
    const GameSetup setup = GameSetup::fromMap(map.value(key("setup")).toMap());
    const Teams teams {teamOf(map.value(key("home")).toMap()), teamOf(map.value(key("away")).toMap())};
    Match match(setup, teams);
    const QString uid = map.value(key("uid")).toString().trimmed();
    if (!uid.isEmpty())
        match.m_uid = uid;
    match.m_revision = MapValues::nonNegative(map.value(key("revision")), 0);
    restoreProgress(match, map);
    return match;
}

SavedClock MatchMap::savedClock(const QVariantMap &map)
{
    const QVariantMap clock = map.value(key("clock")).toMap();
    return SavedClock {
        MapValues::nonNegative(clock.value(key("ms")), 0),
        clock.value(key("running")).toBool(),
        MapValues::nonNegative(clock.value(key("savedAt")), 0),
    };
}

QVariantMap MatchMap::teamMap(const Match &match, Side side)
{
    const Team &team = match.team(side);
    const TeamScore &score = match.score(side);
    return {
        {key("name"), team.name},
        {key("short"), team.shortName},
        {key("color"), team.color.name(QColor::HexRgb).toUpper()},
        {key("points"), score.points},
        {key("sets"), score.sets},
        {key("shootout"), score.shootout},
    };
}

Team MatchMap::teamOf(const QVariantMap &map)
{
    // Cor inválida fica inválida aqui; o Match põe a cor padrão do lado.
    return Team {map.value(key("name")).toString(), map.value(key("short")).toString(),
                 QColor::fromString(map.value(key("color")).toString())};
}

TeamScore MatchMap::scoreOf(const QVariantMap &map)
{
    return TeamScore {countIn(map, "points"), countIn(map, "sets"), countIn(map, "shootout")};
}

QVariantList MatchMap::setsMap(const QList<SetScore> &sets)
{
    QVariantList list;
    for (const SetScore &set : sets)
        list.append(QVariant(QVariantList {set.home, set.away}));
    return list;
}

QList<SetScore> MatchMap::setsOf(const QVariantList &list, int max)
{
    QList<SetScore> sets;
    for (const QVariant &item : list) {
        const QVariantList pair = item.toList();
        if (pair.size() != 2 || sets.size() >= max)
            continue;
        sets.append(SetScore {MapValues::intIn(pair.at(0), 0, MaxPoints, 0),
                              MapValues::intIn(pair.at(1), 0, MaxPoints, 0)});
    }
    return sets;
}

// Pontos, período, sets, acréscimos e relógio (parado) do jogo gravado.
void MatchMap::restoreProgress(Match &match, const QVariantMap &map)
{
    match.m_scores = {scoreOf(map.value(key("home")).toMap()), scoreOf(map.value(key("away")).toMap())};
    const int lastPeriod = int(match.m_rules.periods.size()) - 1;
    match.m_periodIndex = MapValues::intIn(map.value(key("period")), 0, lastPeriod, 0);
    if (match.m_rules.usesSets)
        match.m_setScores = setsOf(map.value(key("sets")).toList(), match.m_setup.bestOf);
    match.setAddedMinutes(MapValues::intIn(map.value(key("added")), 0, Match::MaxAddedMinutes, 0));
    match.setClock(savedClock(map).ms, 0);
}

} // namespace take::placar

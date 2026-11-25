#include "MatchMap.h"
#include "TeamColors.h"

#include <QTest>

using namespace fourclip::placar;

namespace {

constexpr qint64 Second = 1000;
constexpr qint64 Minute = 60 * Second;
constexpr qint64 Wall = 1764531671000;

Teams teams()
{
    return {Team {QStringLiteral("Mocidade Sede"), QStringLiteral("SED"), TeamColors::colorOf(QStringLiteral("red"))},
            Team {QStringLiteral("Mocidade Vila Nova"), QStringLiteral("VNV"),
                  TeamColors::colorOf(QStringLiteral("blue"))}};
}

// Futebol no 2º tempo, 2 × 1, relógio correndo em 67:12 no instante 1000, +3 de acréscimos.
Match playedMatch()
{
    Match match(SportRules::defaultsFor(Sport::Football), teams());
    match.setPoints(Side::Home, 2);
    match.setPoints(Side::Away, 1);
    match.goToPeriod(2);
    match.setClock(67 * Minute + 12 * Second, 1000);
    match.startClock(1000);
    match.setAddedMinutes(3);
    match.setRevision(37);
    return match;
}

} // namespace

// Match ↔ QVariantMap: ida e volta, mapa estragado e versão.
class TestMatchMap : public QObject
{
    Q_OBJECT

private slots:
    void roundTripKeepsTheGameWithTheClockPaused()
    {
        const Match match = playedMatch();
        const QVariantMap map = match.toMap(1000, Wall);
        const Match read = Match::fromMap(map);
        QCOMPARE(read.uid(), match.uid());
        QCOMPARE(read.revision(), 37);
        QCOMPARE(read.setup(), match.setup());
        QCOMPARE(read.team(Side::Home), match.team(Side::Home));
        QCOMPARE(read.team(Side::Away), match.team(Side::Away));
        QCOMPARE(read.score(Side::Home), match.score(Side::Home));
        QCOMPARE(read.score(Side::Away).points, 1);
        QCOMPARE(read.periodIndex(), 2);
        QCOMPARE(read.addedMinutes(), 3);
        QVERIFY(!read.clock().running()); // quem abre decide se continua
        QCOMPARE(read.clockDisplayMs(999999), 67 * Minute + 12 * Second);

        const SavedClock saved = MatchMap::savedClock(map);
        QVERIFY(saved.running);
        QCOMPARE(saved.ms, 67 * Minute + 12 * Second);
        QCOMPARE(saved.savedAtMs, Wall);
    }

    void writesTheDocumentedFormat()
    {
        const QVariantMap map = playedMatch().toMap(1000, Wall);
        QCOMPARE(map.value(QStringLiteral("version")).toInt(), MatchMap::Version);
        QCOMPARE(map.value(QStringLiteral("period")).toInt(), 2);
        const QVariantMap home = map.value(QStringLiteral("home")).toMap();
        QCOMPARE(home.value(QStringLiteral("short")).toString(), QStringLiteral("SED"));
        QCOMPARE(home.value(QStringLiteral("color")).toString(), QStringLiteral("#D92D20"));
        QCOMPARE(home.value(QStringLiteral("points")).toInt(), 2);
        const QVariantMap setup = map.value(QStringLiteral("setup")).toMap();
        QCOMPARE(setup.value(QStringLiteral("sport")).toString(), QStringLiteral("football"));
        const QVariantMap clock = map.value(QStringLiteral("clock")).toMap();
        QCOMPARE(clock.value(QStringLiteral("ms")).toLongLong(), 67 * Minute + 12 * Second);
        QVERIFY(clock.value(QStringLiteral("running")).toBool());
    }

    void volleyballSetsRoundTrip()
    {
        Match match(SportRules::defaultsFor(Sport::Volleyball), teams());
        match.setPoints(Side::Home, 25);
        match.setPoints(Side::Away, 20);
        match.nextPeriod();
        match.setPoints(Side::Away, 7);
        const Match read = Match::fromMap(match.toMap(0, Wall));
        QCOMPARE(read.setScores(), match.setScores());
        QCOMPARE(read.score(Side::Home).sets, 1);
        QCOMPARE(read.score(Side::Away).points, 7);
        QCOMPARE(read.periodIndex(), 1);
    }

    void brokenMapFallsBackToDefaults()
    {
        const QVariantMap broken {
            {QStringLiteral("setup"), QStringLiteral("x")},
            {QStringLiteral("home"), 5},
            {QStringLiteral("away"),
             QVariantMap {{QStringLiteral("points"), -4}, {QStringLiteral("color"), QStringLiteral("not")}}},
            {QStringLiteral("period"), 99},
            {QStringLiteral("added"), -3},
            {QStringLiteral("revision"), QStringLiteral("abc")},
            {QStringLiteral("sets"), QVariantList {QVariantList {25, 20}}},
            {QStringLiteral("clock"), QVariantMap {{QStringLiteral("ms"), -5}}},
        };
        const Match read = Match::fromMap(broken);
        QCOMPARE(read.setup(), SportRules::defaultsFor(Sport::Football));
        QVERIFY(!read.uid().isEmpty());
        QCOMPARE(read.revision(), 0);
        QCOMPARE(read.periodIndex(), 0);
        QCOMPARE(read.addedMinutes(), 0);
        QCOMPARE(read.score(Side::Away).points, 0);
        QCOMPARE(read.team(Side::Home).color, TeamColors::defaultFor(Side::Home));
        QCOMPARE(read.team(Side::Away).color, TeamColors::defaultFor(Side::Away));
        QVERIFY(read.setScores().isEmpty()); // sets só valem no vôlei
        QCOMPARE(read.clockDisplayMs(0), 0);

        const Match empty = Match::fromMap({});
        QCOMPARE(empty.setup(), SportRules::defaultsFor(Sport::Football));
        QVERIFY(!MatchMap::savedClock({}).running);
    }

    void readsAMapWithoutVersion()
    {
        QVariantMap map = playedMatch().toMap(1000, Wall);
        map.remove(QStringLiteral("version"));
        QCOMPARE(Match::fromMap(map).score(Side::Home).points, 2);
    }
};

QTEST_GUILESS_MAIN(TestMatchMap)
#include "tst_sb_map.moc"

#include "SportRules.h"

#include <QTest>

using namespace fourclip::placar;

namespace {

QList<PeriodKind> kindsOf(const SportRules &rules)
{
    QList<PeriodKind> kinds;
    for (const Period &period : rules.periods)
        kinds.append(period.kind);
    return kinds;
}

} // namespace

// Regras de cada esporte: períodos, relógio, botões de pontos e limites do formulário.
class TestSportRules : public QObject
{
    Q_OBJECT

private slots:
    void footballHasAccumulatedHalvesAndOptionalExtras()
    {
        const SportRules rules = SportRules::of(SportRules::defaultsFor(Sport::Football));
        const QList<PeriodKind> expected {PeriodKind::Regular, PeriodKind::Break,    PeriodKind::Regular,
                                          PeriodKind::Extra,   PeriodKind::Extra,    PeriodKind::Shootout,
                                          PeriodKind::End};
        QCOMPARE(kindsOf(rules), expected);
        QCOMPARE(rules.periods.at(0).lengthMs, 45 * MinuteMs);
        QCOMPARE(rules.periods.at(1).startMs, 45 * MinuteMs); // intervalo: o relógio fica em 45:00
        QCOMPARE(rules.periods.at(2).startMs, 45 * MinuteMs); // o 2º tempo começa em 45:00
        QCOMPARE(rules.periods.at(3).startMs, 90 * MinuteMs);
        QCOMPARE(rules.periods.at(3).lengthMs, 15 * MinuteMs);
        QCOMPARE(rules.periods.at(4).startMs, 105 * MinuteMs);
        QCOMPARE(rules.periods.at(4).number, 2);
        QVERIFY(!rules.periods.at(1).hasClock());
        QVERIFY(rules.periods.at(3).isOptional());
        QVERIFY(rules.periods.at(5).isOptional());
        QVERIFY(rules.hasClock);
        QVERIFY(rules.allowsAddedTime);
        QVERIFY(!rules.usesSets);
        QCOMPARE(rules.pointButtons, QList<int> {1});
    }

    void futsalCountsDownWithShortExtras()
    {
        const GameSetup setup = SportRules::defaultsFor(Sport::Futsal);
        QCOMPARE(setup.direction, ClockDirection::Down);
        QCOMPARE(setup.periodMinutes, 20);
        const SportRules rules = SportRules::of(setup);
        QCOMPARE(rules.periods.size(), 7);
        QCOMPARE(rules.periods.at(2).startMs, 0); // regressivo: cada tempo começa do zero
        QCOMPARE(rules.periods.at(3).lengthMs, 5 * MinuteMs);
        QVERIFY(!rules.allowsAddedTime);
    }

    void volleyballHasSetsWithoutClock()
    {
        const SportRules five = SportRules::of(SportRules::defaultsFor(Sport::Volleyball));
        QVERIFY(!five.hasClock);
        QVERIFY(five.usesSets);
        QVERIFY(!five.allowsAddedTime);
        QCOMPARE(five.periods.size(), 6); // 5 sets + Fim de jogo
        QCOMPARE(five.periods.at(4).number, 5);
        QVERIFY(!five.periods.at(0).hasClock());

        GameSetup bestOfThree = SportRules::defaultsFor(Sport::Volleyball);
        bestOfThree.bestOf = 3;
        QCOMPARE(SportRules::of(bestOfThree).periods.size(), 4);
    }

    void basketballHasQuartersAndThreePointButtons()
    {
        const SportRules rules = SportRules::of(SportRules::defaultsFor(Sport::Basketball));
        const QList<PeriodKind> expected {PeriodKind::Regular, PeriodKind::Regular, PeriodKind::Break,
                                          PeriodKind::Regular, PeriodKind::Regular, PeriodKind::Extra,
                                          PeriodKind::Extra,   PeriodKind::Extra,   PeriodKind::End};
        QCOMPARE(kindsOf(rules), expected);
        QCOMPARE(rules.periods.at(3).number, 3);
        QCOMPARE(rules.periods.at(0).lengthMs, 10 * MinuteMs);
        QCOMPARE(rules.periods.at(7).lengthMs, 5 * MinuteMs);
        QCOMPARE(rules.pointButtons, (QList<int> {1, 2, 3}));
    }

    void otherUsesTheChosenPeriodsAndLength()
    {
        GameSetup setup = SportRules::defaultsFor(Sport::Other);
        setup.periods = 4;
        setup.periodMinutes = 12;
        setup.direction = ClockDirection::Down;
        const SportRules rules = SportRules::of(setup);
        QCOMPARE(rules.periods.size(), 5);
        QCOMPARE(rules.periods.at(3).lengthMs, 12 * MinuteMs);
        QVERIFY(!rules.allowsAddedTime);
    }

    void durationChangesOnlyRegularPeriods()
    {
        GameSetup setup = SportRules::defaultsFor(Sport::Football);
        setup.periodMinutes = 30;
        const SportRules rules = SportRules::of(setup);
        QCOMPARE(rules.periods.at(2).startMs, 30 * MinuteMs);
        QCOMPARE(rules.periods.at(3).lengthMs, 15 * MinuteMs);
    }

    void valuesOutOfLimitsFallBackToTheSportDefaults()
    {
        GameSetup setup {Sport::Other, 0, ClockDirection::Up, 4, 9};
        const GameSetup normalized = setup.normalized();
        QCOMPARE(normalized.periodMinutes, 20);
        QCOMPARE(normalized.bestOf, 5);
        QCOMPARE(normalized.periods, 2);
        QCOMPARE(SportRules::of(setup).periods.size(), 3);

        const GameSetup broken = GameSetup::fromMap({{QStringLiteral("sport"), QStringLiteral("chess")},
                                                     {QStringLiteral("periodMinutes"), QStringLiteral("abc")},
                                                     {QStringLiteral("bestOf"), 4},
                                                     {QStringLiteral("periods"), 99}});
        QCOMPARE(broken, SportRules::defaultsFor(Sport::Football));
    }

    void eachSportShowsItsOwnSetupFields()
    {
        const GameSetup::Fields football = GameSetup::fieldsFor(Sport::Football);
        QVERIFY(football.periodMinutes && football.direction && !football.bestOf && !football.periods);
        const GameSetup::Fields volley = GameSetup::fieldsFor(Sport::Volleyball);
        QVERIFY(!volley.periodMinutes && !volley.direction && volley.bestOf && !volley.periods);
        QVERIFY(GameSetup::fieldsFor(Sport::Other).periods);
    }

    void setupRoundTripsThroughTheMap()
    {
        const GameSetup setup {Sport::Basketball, 12, ClockDirection::Up, 3, 3};
        QCOMPARE(GameSetup::fromMap(setup.toMap()), setup);
        QCOMPARE(setup.toMap().value(QStringLiteral("sport")).toString(), QStringLiteral("basketball"));
        QCOMPARE(setup.toMap().value(QStringLiteral("direction")).toString(), QStringLiteral("up"));
    }

    void sportKeysRoundTrip()
    {
        for (const Sport sport : SportKeys::all())
            QCOMPARE(SportKeys::sportOf(SportKeys::key(sport)), std::optional<Sport>(sport));
        QCOMPARE(SportKeys::all().size(), 5);
        QVERIFY(!SportKeys::sportOf(QStringLiteral("rugby")).has_value());
        QCOMPARE(SportKeys::directionOf(QStringLiteral("down")), std::optional<ClockDirection>(ClockDirection::Down));
    }
};

QTEST_GUILESS_MAIN(TestSportRules)
#include "tst_sb_rules.moc"

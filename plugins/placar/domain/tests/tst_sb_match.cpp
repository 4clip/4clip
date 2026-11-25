#include "Match.h"
#include "TeamColors.h"

#include <QTest>

#include <limits>

using namespace fourclip::placar;

namespace {

constexpr qint64 Minute = 60 * 1000;
constexpr int FootballSecondHalf = 2;
constexpr int FootballFirstExtra = 3;
constexpr int FootballShootout = 5;
constexpr int FootballEnd = 6;

Match football()
{
    return Match(SportRules::defaultsFor(Sport::Football));
}

} // namespace

// Pontos, períodos, acréscimos, times e zerar o jogo.
class TestMatch : public QObject
{
    Q_OBJECT

private slots:
    void pointsNeverGoNegative()
    {
        Match match = football();
        QVERIFY(!match.addPoints(Side::Home, -1));
        QVERIFY(!match.addPoints(Side::Home, 0));
        QVERIFY(match.addPoints(Side::Home, 1));
        QVERIFY(match.addPoints(Side::Away, 2));
        QCOMPARE(match.score(Side::Home).points, 1);
        QCOMPARE(match.score(Side::Away).points, 2);
        QVERIFY(match.addPoints(Side::Home, -1));
        QCOMPARE(match.score(Side::Home).points, 0);
        QVERIFY(!match.setPoints(Side::Away, -3));
        QVERIFY(match.setPoints(Side::Away, 5));
        QVERIFY(!match.setPoints(Side::Away, 5)); // igual: nada muda
    }

    // Antes 10000 era aceito ao vivo e voltava 0 ao reabrir; INT_MAX + 1 estourava o int.
    void pointsStopAtTheLimitThePresetReads()
    {
        Match match = football();
        QVERIFY(!match.setPoints(Side::Home, Match::MaxPoints + 1));
        QVERIFY(match.setPoints(Side::Home, Match::MaxPoints));
        QVERIFY(!match.addPoints(Side::Home, 1));
        QVERIFY(!match.addPoints(Side::Home, std::numeric_limits<int>::max()));
        QCOMPARE(match.score(Side::Home).points, Match::MaxPoints);
        QVERIFY(!match.addPoints(Side::Away, std::numeric_limits<int>::min()));
        QVERIFY(match.canRemovePoint(Side::Home));
        QVERIFY(!match.canRemovePoint(Side::Away)); // 0: o −1 fica desligado
    }

    void shootoutGoalsGoToTheShootoutCount()
    {
        Match match = football();
        QVERIFY(match.addPoints(Side::Home, 1));
        QVERIFY(match.goToPeriod(FootballShootout));
        QVERIFY(match.addPoints(Side::Home, 1));
        QVERIFY(match.addPoints(Side::Away, 1));
        QCOMPARE(match.score(Side::Home).points, 1);
        QCOMPARE(match.score(Side::Home).shootout, 1);
        QCOMPARE(match.score(Side::Away).shootout, 1);
    }

    void changingPeriodPausesAndRewindsTheClockAndClearsAddedTime()
    {
        Match match = football();
        QVERIFY(match.startClock(0));
        QVERIFY(match.setAddedMinutes(3));
        QVERIFY(match.nextPeriod());
        QCOMPARE(match.periodIndex(), 1);
        QVERIFY(!match.clock().running());
        QCOMPARE(match.addedMinutes(), 0);
        QVERIFY(match.nextPeriod());
        QCOMPARE(match.periodIndex(), FootballSecondHalf);
        QCOMPARE(match.clockDisplayMs(10 * Minute), 45 * Minute);
    }

    void nextPeriodSkipsExtrasAndStopsAtTheEnd()
    {
        Match match = football();
        QVERIFY(match.goToPeriod(FootballSecondHalf));
        QVERIFY(match.nextPeriod());
        QCOMPARE(match.periodIndex(), FootballEnd);
        QVERIFY(match.isOver());
        QVERIFY(!match.nextPeriod());
        QVERIFY(!match.addPoints(Side::Home, 1)); // Fim de jogo
        QVERIFY(match.previousPeriod());
        QCOMPARE(match.periodIndex(), FootballSecondHalf); // volta sem passar pelos extras
    }

    void extrasOnlyThroughGoToPeriod()
    {
        Match match = football();
        QVERIFY(match.goToPeriod(FootballFirstExtra));
        QCOMPARE(match.period().kind, PeriodKind::Extra);
        QCOMPARE(match.clockDisplayMs(0), 90 * Minute);
        QVERIFY(match.nextPeriod());
        QCOMPARE(match.period().kind, PeriodKind::Extra);
        QVERIFY(match.nextPeriod());
        QCOMPARE(match.period().kind, PeriodKind::Shootout);
        QVERIFY(match.nextPeriod());
        QVERIFY(match.isOver());
        QVERIFY(!match.goToPeriod(FootballEnd)); // já está nele
        QVERIFY(!match.goToPeriod(99));
        QVERIFY(!match.goToPeriod(-1));
    }

    void addedTimeOnlyCountingUpInAPeriodWithClock()
    {
        Match match = football();
        QVERIFY(match.addAddedMinutes(1));
        QVERIFY(match.addAddedMinutes(2));
        QCOMPARE(match.addedMinutes(), 3);
        QVERIFY(!match.setAddedMinutes(Match::MaxAddedMinutes + 1));
        QVERIFY(!match.addAddedMinutes(-4));
        QVERIFY(match.goToPeriod(1)); // intervalo
        QVERIFY(!match.addAddedMinutes(1));

        Match futsal(SportRules::defaultsFor(Sport::Futsal));
        QVERIFY(!futsal.addAddedMinutes(1));
    }

    void resetKeepsTheTeams()
    {
        Match match = football();
        QVERIFY(match.setTeam(Side::Home, Team {QStringLiteral("Mocidade Sede"), QStringLiteral("sed"), {}}));
        QVERIFY(match.addPoints(Side::Home, 2));
        QVERIFY(match.goToPeriod(FootballSecondHalf));
        QVERIFY(match.startClock(0));
        match.reset();
        QCOMPARE(match.score(Side::Home).points, 0);
        QCOMPARE(match.periodIndex(), 0);
        QVERIFY(!match.clock().running());
        QCOMPARE(match.clockDisplayMs(Minute), 0);
        QCOMPARE(match.team(Side::Home).name, QStringLiteral("Mocidade Sede"));
        QCOMPARE(match.team(Side::Home).shortName, QStringLiteral("SED"));
    }

    void teamsAreNormalized()
    {
        Match match = football();
        QCOMPARE(match.team(Side::Home).color, TeamColors::defaultFor(Side::Home));
        QCOMPARE(match.team(Side::Away).color, TeamColors::defaultFor(Side::Away));
        QVERIFY(match.setTeam(Side::Away, Team {QStringLiteral("  Vila Nova "), QStringLiteral("vilanova"),
                                                TeamColors::colorOf(QStringLiteral("green"))}));
        QCOMPARE(match.team(Side::Away).name, QStringLiteral("Vila Nova"));
        QCOMPARE(match.team(Side::Away).shortName, QStringLiteral("VILA"));
        QVERIFY(!match.setTeam(Side::Away, match.team(Side::Away)));
    }

    void basketballAddsTwoAndThreePoints()
    {
        Match match(SportRules::defaultsFor(Sport::Basketball));
        QVERIFY(match.addPoints(Side::Home, 3));
        QVERIFY(match.addPoints(Side::Home, 2));
        QCOMPARE(match.score(Side::Home).points, 5);
    }

    void changingTheSetupResetsTheGame()
    {
        Match match = football();
        QVERIFY(match.addPoints(Side::Home, 1));
        match.changeSetup(SportRules::defaultsFor(Sport::Volleyball));
        QCOMPARE(match.setup().sport, Sport::Volleyball);
        QVERIFY(match.rules().usesSets);
        QCOMPARE(match.score(Side::Home).points, 0);
    }

    // Antes o mesmo esporte escolhido de novo zerava o jogo.
    void theSameSetupChangesNothing()
    {
        Match match = football();
        QVERIFY(match.addPoints(Side::Home, 1));
        QVERIFY(!match.changeSetup(SportRules::defaultsFor(Sport::Football)));
        QCOMPARE(match.score(Side::Home).points, 1);
        GameSetup shorter = match.setup();
        shorter.periodMinutes = 40;
        QVERIFY(match.changeSetup(shorter));
        QCOMPARE(match.score(Side::Home).points, 0);
    }

    void nextAndBackFollowTheRules()
    {
        Match match = football();
        QVERIFY(match.canGoNext());
        QVERIFY(!match.canGoBack());
        QVERIFY(match.goToPeriod(FootballEnd));
        QVERIFY(!match.canGoNext());
        QVERIFY(!match.canChangePoints());
        Match volley(SportRules::defaultsFor(Sport::Volleyball));
        QVERIFY(!volley.canGoNext()); // set empatado não fecha
        QVERIFY(volley.addPoints(Side::Home, 1));
        QVERIFY(volley.canGoNext());
        QVERIFY(volley.nextPeriod());
        QVERIFY(volley.canGoBack());
    }

    void pointsInPlayFollowThePeriod()
    {
        Match match = football();
        QVERIFY(match.addPoints(Side::Home, 2));
        QCOMPARE(match.pointsInPlay(Side::Home), 2);
        QVERIFY(match.goToPeriod(FootballShootout));
        QCOMPARE(match.pointsInPlay(Side::Home), 0); // nos pênaltis, +1/−1 mexem nos pênaltis
        QVERIFY(match.addPoints(Side::Home, 1));
        QCOMPARE(match.pointsInPlay(Side::Home), 1);
    }

    void startedAfterPointsPeriodOrClock()
    {
        Match fresh = football();
        QVERIFY(!fresh.hasStarted(0));
        Match scored = football();
        QVERIFY(scored.addPoints(Side::Away, 1));
        QVERIFY(scored.hasStarted(0));
        Match later = football();
        QVERIFY(later.nextPeriod());
        QVERIFY(later.hasStarted(0));
        Match ticking = football();
        QVERIFY(ticking.startClock(0));
        QVERIFY(!ticking.hasStarted(0));
        QVERIFY(ticking.hasStarted(1000));
        ticking.reset();
        QVERIFY(!ticking.hasStarted(5000));
    }

    void eachMatchHasItsOwnUid()
    {
        QVERIFY(!football().uid().isEmpty());
        QVERIFY(football().uid() != football().uid());
    }
};

QTEST_GUILESS_MAIN(TestMatch)
#include "tst_sb_match.moc"

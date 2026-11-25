#include "Match.h"

#include <QTest>

using namespace fourclip::placar;

namespace {

Match volleyball(int bestOf)
{
    GameSetup setup = SportRules::defaultsFor(Sport::Volleyball);
    setup.bestOf = bestOf;
    return Match(setup);
}

void playSet(Match &match, int home, int away)
{
    QVERIFY(match.setPoints(Side::Home, home));
    QVERIFY(match.setPoints(Side::Away, away));
    QVERIFY(match.nextPeriod());
}

} // namespace

// Vôlei: "Próximo período" fecha o set, e o jogo acaba quando alguém leva a maioria dos sets.
class TestVolleyball : public QObject
{
    Q_OBJECT

private slots:
    void closingASetGivesItToTheLeader()
    {
        Match match = volleyball(5);
        playSet(match, 25, 20);
        QCOMPARE(match.score(Side::Home).sets, 1);
        QCOMPARE(match.score(Side::Away).sets, 0);
        QCOMPARE(match.score(Side::Home).points, 0);
        QCOMPARE(match.score(Side::Away).points, 0);
        QCOMPARE(match.setScores(), (QList<SetScore> {{25, 20}}));
        QCOMPARE(match.periodIndex(), 1);
        QCOMPARE(match.period().number, 2);
    }

    void tiedSetCannotBeClosed()
    {
        Match match = volleyball(5);
        QVERIFY(match.setPoints(Side::Home, 10));
        QVERIFY(match.setPoints(Side::Away, 10));
        QVERIFY(!match.nextPeriod());
        QCOMPARE(match.periodIndex(), 0);
        QVERIFY(match.setScores().isEmpty());
    }

    void bestOfThreeEndsWithTwoSets()
    {
        Match match = volleyball(3);
        playSet(match, 20, 25);
        QVERIFY(!match.isOver());
        playSet(match, 23, 25);
        QVERIFY(match.isOver());
        QCOMPARE(match.score(Side::Away).sets, 2);
        QCOMPARE(match.periodIndex(), 3); // Fim de jogo, sem jogar o 3º set
        QVERIFY(!match.nextPeriod());
    }

    void bestOfFiveNeedsThreeSets()
    {
        Match match = volleyball(5);
        playSet(match, 25, 20);
        playSet(match, 25, 22);
        QVERIFY(!match.isOver());
        playSet(match, 25, 18);
        QVERIFY(match.isOver());
        QCOMPARE(match.setScores().size(), 3);
    }

    void previousPeriodReopensTheLastSet()
    {
        Match match = volleyball(5);
        playSet(match, 25, 20);
        QVERIFY(match.previousPeriod());
        QCOMPARE(match.periodIndex(), 0);
        QCOMPARE(match.score(Side::Home).points, 25);
        QCOMPARE(match.score(Side::Away).points, 20);
        QCOMPARE(match.score(Side::Home).sets, 0);
        QVERIFY(match.setScores().isEmpty());
        QVERIFY(!match.previousPeriod());
    }

    void setsHaveNoClock()
    {
        Match match = volleyball(5);
        QVERIFY(!match.periodHasClock());
        QVERIFY(!match.toggleClock(0));
        QVERIFY(!match.addAddedMinutes(1));
    }
};

QTEST_GUILESS_MAIN(TestVolleyball)
#include "tst_sb_volley.moc"

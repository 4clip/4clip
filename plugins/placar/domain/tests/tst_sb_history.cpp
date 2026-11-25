#include "MatchHistory.h"

#include <QTest>

using namespace fourclip::placar;

namespace {

Match football()
{
    return Match(SportRules::defaultsFor(Sport::Football));
}

} // namespace

// Desfazer: até 20 passos; ponto desfeito não mexe no relógio que corre, período desfeito volta
// o relógio parado.
class TestMatchHistory : public QObject
{
    Q_OBJECT

private slots:
    void undoingAPointKeepsTheRunningClock()
    {
        Match match = football();
        MatchHistory history;
        QVERIFY(match.startClock(0));
        history.record(match, UndoClock::Keep, 1000);
        QVERIFY(match.addPoints(Side::Home, 1));
        QVERIFY(history.undo(match));
        QCOMPARE(match.score(Side::Home).points, 0);
        QVERIFY(match.clock().running());
        QCOMPARE(match.clock().elapsed(5000), 5000);
        QVERIFY(!history.canUndo());
    }

    void undoingAPeriodChangeBringsTheClockBackPaused()
    {
        Match match = football();
        MatchHistory history;
        QVERIFY(match.startClock(0));
        history.record(match, UndoClock::Restore, 10000);
        QVERIFY(match.nextPeriod());
        QVERIFY(history.undo(match));
        QCOMPARE(match.periodIndex(), 0);
        QVERIFY(!match.clock().running());
        QCOMPARE(match.clockDisplayMs(60000), 10000);
    }

    void undoKeepsTheRevisionGrowing()
    {
        Match match = football();
        MatchHistory history;
        history.record(match, UndoClock::Keep, 0);
        QVERIFY(match.addPoints(Side::Away, 1));
        match.setRevision(7);
        QVERIFY(history.undo(match));
        QCOMPARE(match.revision(), 7);
        QCOMPARE(match.score(Side::Away).points, 0);
    }

    void keepsAtMostTwentySteps()
    {
        Match match = football();
        MatchHistory history;
        for (int step = 0; step < 25; ++step) {
            history.record(match, UndoClock::Keep, 0);
            QVERIFY(match.addPoints(Side::Home, 1));
        }
        QCOMPARE(history.size(), MatchHistory::MaxSteps);
        while (history.undo(match)) {
        }
        QCOMPARE(match.score(Side::Home).points, 5); // os 5 primeiros passos saíram
    }

    void nothingToUndo()
    {
        Match match = football();
        MatchHistory history;
        QVERIFY(!history.canUndo());
        QVERIFY(!history.undo(match));
        history.record(match, UndoClock::Keep, 0);
        history.clear();
        QVERIFY(!history.canUndo());
    }
};

QTEST_GUILESS_MAIN(TestMatchHistory)
#include "tst_sb_history.moc"

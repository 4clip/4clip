#include "Match.h"
#include "MatchClock.h"

#include <QTest>

using namespace fourclip::placar;

namespace {

constexpr qint64 Second = 1000;
constexpr qint64 Minute = 60 * Second;

Match matchOf(Sport sport)
{
    return Match(SportRules::defaultsFor(sport));
}

} // namespace

// Relógio do período, com `nowMs` falso: progressivo acumulado, regressivo que para em 0:00.
class TestMatchClock : public QObject
{
    Q_OBJECT

private slots:
    void startsPausesAndResumes()
    {
        MatchClock clock;
        QVERIFY(!clock.running());
        clock.start(1000);
        QVERIFY(clock.running());
        QCOMPARE(clock.elapsed(4000), 3000);
        clock.start(4000); // já corre: nada muda
        QCOMPARE(clock.elapsed(5000), 4000);
        clock.pause(5000);
        QCOMPARE(clock.elapsed(9000), 4000);
        clock.start(10000);
        QCOMPARE(clock.elapsed(11000), 5000);
    }

    void adjustNeverGoesBelowZero()
    {
        MatchClock clock = MatchClock::paused(2000);
        clock.adjust(-5000, 0);
        QCOMPARE(clock.elapsed(0), 0);
        clock.adjust(Minute, 0);
        QCOMPARE(clock.elapsed(0), Minute);
    }

    void setWhileRunningKeepsRunning()
    {
        MatchClock clock;
        clock.start(0);
        clock.set(10000, 5000);
        QVERIFY(clock.running());
        QCOMPARE(clock.elapsed(6000), 11000);
    }

    void setClockAsShownInTheAccumulatedSecondHalf()
    {
        Match match = matchOf(Sport::Football);
        QVERIFY(match.goToPeriod(2));
        QCOMPARE(match.clockDisplayMs(0), 45 * Minute);
        QVERIFY(match.setClock(67 * Minute + 12 * Second, 0));
        QCOMPARE(match.clockDisplayMs(0), 67 * Minute + 12 * Second);
        QCOMPARE(match.clock().elapsed(0), 22 * Minute + 12 * Second);
    }

    void setClockAsShownCountingDown()
    {
        Match match = matchOf(Sport::Futsal);
        QCOMPARE(match.clockDisplayMs(0), 20 * Minute);
        QVERIFY(match.setClock(5 * Minute, 0));
        QCOMPARE(match.clockDisplayMs(0), 5 * Minute);
        QCOMPARE(match.clock().elapsed(0), 15 * Minute);
        QVERIFY(match.adjustClock(Second, 0)); // +1 s no mostrado
        QCOMPARE(match.clockDisplayMs(0), 5 * Minute + Second);
        QVERIFY(!match.setClock(-1, 0));
        QVERIFY(!match.setClock(25 * Minute, 0)); // acima da duração do período: recusado
        QCOMPARE(match.clockDisplayMs(0), 5 * Minute + Second);
    }

    // Antes ia em silêncio para 45:00, e a tela não mostrava o aviso de valor inválido.
    void setClockBeforeTheStartOfTheSecondHalfIsRefused()
    {
        Match match = matchOf(Sport::Football);
        QVERIFY(match.goToPeriod(2));
        QVERIFY(match.setClock(50 * Minute, 0));
        QVERIFY(!match.setClock(40 * Minute, 0));
        QCOMPARE(match.clockDisplayMs(0), 50 * Minute);
        QVERIFY(match.setClock(45 * Minute, 0)); // o começo do período vale
        QVERIFY(match.adjustClock(-Minute, 0));  // o ajuste para no começo
        QCOMPARE(match.clockDisplayMs(0), 45 * Minute);
    }

    void countdownStopsAtZero()
    {
        Match match = matchOf(Sport::Futsal);
        QVERIFY(match.startClock(0));
        QVERIFY(!match.settle(10 * Minute));
        QCOMPARE(match.clockDisplayMs(20 * Minute + 500), 0);
        QVERIFY(match.settle(20 * Minute + 500));
        QVERIFY(!match.clock().running());
        QCOMPARE(match.clockDisplayMs(30 * Minute), 0);
        QVERIFY(!match.settle(30 * Minute));
        QVERIFY(!match.startClock(30 * Minute)); // já em 0:00
    }

    void countUpPassesTheEndOfThePeriod()
    {
        Match match = matchOf(Sport::Football);
        QVERIFY(match.toggleClock(0));
        QVERIFY(!match.settle(50 * Minute));
        QVERIFY(match.clock().running());
        QCOMPARE(match.clockDisplayMs(50 * Minute), 50 * Minute);
        QVERIFY(match.toggleClock(50 * Minute));
        QVERIFY(!match.clock().running());
    }

    void periodsWithoutClockRefuseClockCommands()
    {
        Match match = matchOf(Sport::Football);
        QVERIFY(match.goToPeriod(1)); // intervalo
        QVERIFY(!match.periodHasClock());
        QVERIFY(!match.toggleClock(0));
        QVERIFY(!match.setClock(Minute, 0));
        QVERIFY(!match.adjustClock(Second, 0));

        Match volleyball = matchOf(Sport::Volleyball);
        QVERIFY(!volleyball.startClock(0));
    }
};

QTEST_GUILESS_MAIN(TestMatchClock)
#include "tst_sb_clock.moc"

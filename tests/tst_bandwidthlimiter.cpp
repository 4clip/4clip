#include "BandwidthLimiter.h"

#include <QTest>

using namespace fourclip;

// Token bucket com relógio injetável: folga de um segundo, espera proporcional ao que falta,
// média no limite, 0 sem limite.
class TestBandwidthLimiter : public QObject
{
    Q_OBJECT

private:
    qint64 nowMs = 0;
    BandwidthLimiter limiter {[this] { return nowMs; }};

private slots:
    void init()
    {
        nowMs = 0;
        limiter.setBytesPerSecond(0);
    }

    void unlimitedNeverWaits()
    {
        QCOMPARE(limiter.reserve(100 * 1024 * 1024), 0);
        QCOMPARE(limiter.reserve(100 * 1024 * 1024), 0);
    }

    void startsWithOneSecondOfAllowance()
    {
        limiter.setBytesPerSecond(1000);
        QCOMPARE(limiter.reserve(600), 0);
        QCOMPARE(limiter.reserve(400), 0);
        QCOMPARE(limiter.reserve(500), 500);
    }

    void chunkBiggerThanTheBucketWaitsForTheDebt()
    {
        limiter.setBytesPerSecond(1000);
        QCOMPARE(limiter.reserve(5000), 4000);
        nowMs += 4000;
        QCOMPARE(limiter.reserve(1000), 1000);
    }

    void averageStaysAtTheLimit()
    {
        limiter.setBytesPerSecond(2000);
        qint64 sent = 0;
        for (int i = 0; i < 20; ++i) {
            nowMs += limiter.reserve(1000);
            sent += 1000;
        }
        // 20 000 bytes a 2 000/s com 2 000 de folga: 9 s.
        QCOMPARE(nowMs, 9000);
        QCOMPARE(sent, 20000);
    }

    void idleTimeRefillsOnlyUpToOneSecond()
    {
        limiter.setBytesPerSecond(1000);
        QCOMPARE(limiter.reserve(1000), 0);
        nowMs += 60'000;
        QCOMPARE(limiter.reserve(1000), 0);
        QCOMPARE(limiter.reserve(1), 1);
    }

    void changingTheRateStartsFull()
    {
        limiter.setBytesPerSecond(1000);
        QCOMPARE(limiter.reserve(3000), 2000);
        limiter.setBytesPerSecond(4000);
        QCOMPARE(limiter.reserve(4000), 0);
        QCOMPARE(limiter.bytesPerSecond(), 4000);
    }
};

QTEST_GUILESS_MAIN(TestBandwidthLimiter)
#include "tst_bandwidthlimiter.moc"

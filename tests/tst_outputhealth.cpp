#include "FakeEngine.h"
#include "MemorySecretStore.h"
#include "OutputController.h"
#include "OutputHealth.h"
#include "RecordingController.h"
#include "StreamingController.h"

#include <QSignalSpy>
#include <QTest>

using namespace fourclip;
using fourclip::test::FakeEngine;

class TestOutputHealth : public QObject
{
    Q_OBJECT

private:
    FakeEngine *engine = nullptr;
    MemorySecretStore secrets;
    StreamingController *streaming = nullptr;
    RecordingController *recording = nullptr;
    OutputController *output = nullptr;
    OutputHealth *health = nullptr;

    static OutputStats stats(double kbps, long long dropped, long long total)
    {
        OutputStats s;
        s.streamKbps = kbps;
        s.droppedFrames = dropped;
        s.totalFrames = total;
        return s;
    }

    void goLive() { emit engine->streamingStateChanged(true); }
    void send(const OutputStats &s) { emit engine->outputStatsUpdated(s); }

private slots:
    void init()
    {
        QLocale::setDefault(QLocale(QLocale::Portuguese, QLocale::Brazil));
        engine = new FakeEngine(this);
        streaming = new StreamingController(&secrets, keepChosenMix, this);
        recording = new RecordingController([] { return QStringLiteral("Evento"); }, {}, keepChosenMix, this);
        output = new OutputController(engine, streaming, recording, this);
        health = new OutputHealth(engine, output, this);
    }

    void cleanup()
    {
        delete health;
        delete output;
        delete streaming;
        delete recording;
        delete engine;
    }

    void idleWhileNotStreaming()
    {
        send(stats(6000, 10, 100));
        QCOMPARE(health->level(), OutputHealth::Level::Idle);
        QCOMPARE(health->live(), false);
        QVERIFY(health->bitrateText().isEmpty());
        QCOMPARE(health->droppedFrames(), 0);
    }

    void formatsBitrate_data()
    {
        QTest::addColumn<double>("kbps");
        QTest::addColumn<QString>("expected");
        QTest::newRow("megabits") << 6000.0 << QStringLiteral("6,0 Mb/s");
        QTest::newRow("arredonda") << 4567.0 << QStringLiteral("4,6 Mb/s");
        QTest::newRow("abaixo de 1 Mb/s") << 850.4 << QStringLiteral("850 kb/s");
        QTest::newRow("zero") << 0.0 << QStringLiteral("0 kb/s");
    }

    void formatsBitrate()
    {
        QFETCH(double, kbps);
        QFETCH(QString, expected);
        QCOMPARE(OutputHealth::formatBitrate(kbps), expected);
    }

    void percentIsZeroWithoutFrames()
    {
        goLive();
        send(stats(6000, 0, 0));
        QCOMPARE(health->droppedPercent(), 0.0);
        QCOMPARE(health->level(), OutputHealth::Level::Good);
    }

    void levelFollowsDroppedThresholds_data()
    {
        QTest::addColumn<long long>("dropped");
        QTest::addColumn<OutputHealth::Level>("expected");
        // De 1000 quadros: 1% = 10, 5% = 50. Os limites são "acima de".
        QTest::newRow("nenhum") << 0LL << OutputHealth::Level::Good;
        QTest::newRow("exatamente 1%") << 10LL << OutputHealth::Level::Good;
        QTest::newRow("acima de 1%") << 11LL << OutputHealth::Level::Warning;
        QTest::newRow("exatamente 5%") << 50LL << OutputHealth::Level::Warning;
        QTest::newRow("acima de 5%") << 51LL << OutputHealth::Level::Bad;
    }

    void levelFollowsDroppedThresholds()
    {
        QFETCH(long long, dropped);
        QFETCH(OutputHealth::Level, expected);
        goLive();
        send(stats(6000, dropped, 1000));
        QCOMPARE(health->droppedFrames(), dropped);
        QCOMPARE(health->level(), expected);
    }

    void stalledRateBecomesBadAfterGrace()
    {
        goLive();
        send(stats(6000, 0, 100));
        for (int i = 1; i < OutputHealth::StalledSeconds; ++i) {
            send(stats(0, 0, 100 + i));
            QCOMPARE(health->level(), OutputHealth::Level::Good);
        }
        send(stats(0, 0, 200));
        QCOMPARE(health->level(), OutputHealth::Level::Bad);

        send(stats(5000, 0, 230));
        QCOMPARE(health->level(), OutputHealth::Level::Good);
    }

    // Bug: com dois destinos, um caído (reconectando) não aparecia: a taxa somada do outro
    // continuava acima de zero e o indicador ficava verde.
    void oneStalledDestinationAmongSeveralBecomesBad()
    {
        goLive();
        OutputStats oneDown = stats(3000, 0, 100);
        oneDown.stalledTargets = 1;
        for (int i = 1; i < OutputHealth::StalledSeconds; ++i) {
            send(oneDown);
            QCOMPARE(health->level(), OutputHealth::Level::Good);
        }
        send(oneDown);
        QCOMPARE(health->level(), OutputHealth::Level::Bad);

        send(stats(6000, 0, 150)); // o destino voltou
        QCOMPARE(health->level(), OutputHealth::Level::Good);
    }

    void resetsWhenStreamingStops()
    {
        goLive();
        send(stats(6000, 80, 1000));
        QCOMPARE(health->level(), OutputHealth::Level::Bad);

        QSignalSpy statsSpy(health, &OutputHealth::statsChanged);
        QSignalSpy liveSpy(health, &OutputHealth::liveChanged);
        emit engine->streamingStateChanged(false);

        QCOMPARE(liveSpy.count(), 1);
        QCOMPARE(statsSpy.count(), 1);
        QCOMPARE(health->level(), OutputHealth::Level::Idle);
        QCOMPARE(health->droppedFrames(), 0);
        QCOMPARE(health->droppedPercent(), 0.0);
        QVERIFY(health->bitrateText().isEmpty());
    }

    void notifiesOnlyOnChange()
    {
        goLive();
        send(stats(6000, 0, 100));
        QSignalSpy statsSpy(health, &OutputHealth::statsChanged);
        QSignalSpy levelSpy(health, &OutputHealth::levelChanged);
        send(stats(6000, 0, 100));
        QCOMPARE(statsSpy.count(), 0);
        send(stats(6100, 0, 130));
        QCOMPARE(statsSpy.count(), 1);
        QCOMPARE(levelSpy.count(), 0);
    }

    void clockShowsCurrentTime()
    {
        QCOMPARE(health->clock().size(), 8);
        QSignalSpy clockSpy(health, &OutputHealth::clockChanged);
        QVERIFY(clockSpy.wait(1500));
    }
};

QTEST_GUILESS_MAIN(TestOutputHealth)
#include "tst_outputhealth.moc"

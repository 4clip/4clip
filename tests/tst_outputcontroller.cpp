#include "FakeEngine.h"
#include "OutputController.h"

#include <QSignalSpy>
#include <QTest>

using namespace take;
using take::test::FakeEngine;

class TestOutputController : public QObject
{
    Q_OBJECT

private slots:
    void formatsElapsedTime_data()
    {
        QTest::addColumn<int>("seconds");
        QTest::addColumn<QString>("expected");

        QTest::newRow("zero") << 0 << QStringLiteral("00:00:00");
        QTest::newRow("minutos") << 125 << QStringLiteral("00:02:05");
        QTest::newRow("culto longo") << 2 * 3600 + 41 * 60 + 58 << QStringLiteral("02:41:58");
    }

    void formatsElapsedTime()
    {
        QFETCH(int, seconds);
        QFETCH(QString, expected);
        QCOMPARE(OutputController::formatElapsed(seconds), expected);
    }

    void recordingAndStreamingAreIndependent()
    {
        FakeEngine engine;
        OutputController output(&engine);

        output.toggleRecording();
        QVERIFY(output.recording());
        QVERIFY(engine.recording);
        QVERIFY(!output.streaming());

        output.toggleStreaming();
        QVERIFY(engine.streaming);

        output.toggleRecording();
        QVERIFY(!engine.recording);
        QVERIFY(output.streaming());
    }

    void fullscreenOutputNotifiesOnlyOnChange()
    {
        FakeEngine engine;
        OutputController output(&engine);
        QSignalSpy spy(&output, &OutputController::fullscreenOutputChanged);

        output.setFullscreenOutput(false);
        QCOMPARE(spy.count(), 0);

        output.toggleFullscreenOutput();
        QVERIFY(output.fullscreenOutput());
        QCOMPARE(spy.count(), 1);
    }
};

QTEST_GUILESS_MAIN(TestOutputController)
#include "tst_outputcontroller.moc"

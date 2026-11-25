#include "FakeEngine.h"
#include "MemorySecretStore.h"
#include "OutputController.h"
#include "RecordingController.h"
#include "StreamingController.h"

#include <QFile>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>

using namespace fourclip;
using fourclip::test::FakeEngine;

class TestOutputController : public QObject
{
    Q_OBJECT

private:
    FakeEngine *engine = nullptr;
    MemorySecretStore secrets;
    StreamingController *streaming = nullptr;
    RecordingController *recording = nullptr;
    QTemporaryDir recordingDir;
    OutputController *output = nullptr;

    // Um destino do YouTube pronto para transmitir (com chave).
    QString addReadyYouTube()
    {
        const QString id = streaming->addDestination(QStringLiteral("youtube"));
        streaming->setKey(id, QStringLiteral("abcd-1234"));
        return id;
    }

private slots:
    void init()
    {
        engine = new FakeEngine(this);
        secrets = MemorySecretStore();
        streaming = new StreamingController(&secrets, keepChosenMix, this);
        recording = new RecordingController([] { return QStringLiteral("Evento"); }, {}, keepChosenMix, this);
        recording->update({{QStringLiteral("folder"), recordingDir.path()}});
        output = new OutputController(engine, streaming, recording, this);
    }

    void cleanup()
    {
        delete output;
        delete streaming;
        delete recording;
        delete engine;
    }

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
        addReadyYouTube();

        output->toggleRecording();
        QVERIFY(output->recording());
        QVERIFY(engine->recording);
        QVERIFY(!output->streaming());

        output->toggleStreaming();
        QVERIFY(engine->streaming);

        output->toggleRecording();
        QVERIFY(!engine->recording);
        QVERIFY(output->streaming());
    }

    // A mixagem escolhida em cada destino e na gravação chega ao motor.
    void outputsReachEngineWithTheirMix()
    {
        const QString id = addReadyYouTube();
        streaming->updateDestination(id, {{QStringLiteral("audioMix"), 1}});
        recording->update({{QStringLiteral("audioMix"), 2}});
        output->toggleStreaming();
        output->toggleRecording();
        QCOMPARE(engine->streamTargets.size(), 1);
        QCOMPARE(engine->streamTargets.first().audioMix, 1);
        QCOMPARE(engine->recordingTarget.audioMix, 2);
    }

    void outputThatFailsToStartIsNotShownAsActive()
    {
        engine->acceptOutputs = false;
        QSignalSpy spy(output, &OutputController::recordingChanged);

        output->toggleRecording();

        QVERIFY(engine->recording);      // o pedido chegou ao motor
        QVERIFY(!output->recording());   // mas o REC não acende sem confirmação
        QCOMPARE(spy.count(), 0);
    }

    void fullscreenOutputNotifiesOnlyOnChange()
    {
        QSignalSpy spy(output, &OutputController::fullscreenOutputChanged);

        output->setFullscreenOutput(false);
        QCOMPARE(spy.count(), 0);

        output->toggleFullscreenOutput();
        QVERIFY(output->fullscreenOutput());
        QCOMPARE(spy.count(), 1);
    }

    void streamingWithoutDestinationIsRefusedBeforeTheEngine()
    {
        QSignalSpy failed(output, &OutputController::failed);

        output->toggleStreaming();

        QVERIFY(!engine->streaming);
        QCOMPARE(failed.size(), 1);
        QVERIFY(!failed.first().first().toString().isEmpty());
    }

    void destinationWithoutKeyBlocksStreaming()
    {
        streaming->addDestination(QStringLiteral("youtube"));
        QSignalSpy failed(output, &OutputController::failed);

        output->toggleStreaming();

        QVERIFY(!engine->streaming);
        QCOMPARE(failed.size(), 1);
        QVERIFY(failed.first().first().toString().contains(QStringLiteral("YouTube")));
    }

    void readyDestinationGoesToTheEngineWithKeyAndQuality()
    {
        const QString id = addReadyYouTube();
        streaming->updateDestination(id, {{QStringLiteral("quality"), QStringLiteral("medium")}});

        output->toggleStreaming();

        QVERIFY(engine->streaming);
        QCOMPARE(engine->streamTargets.size(), 1);
        const StreamTarget &target = engine->streamTargets.first();
        QCOMPARE(target.key, QStringLiteral("abcd-1234"));
        QVERIFY(target.server.startsWith(QStringLiteral("rtmp://")));
        QCOMPARE(target.height, 720);
        QCOMPARE(target.videoKbps, 3500);
    }

    void recordWithStreamStartsRecordingToo()
    {
        addReadyYouTube();
        streaming->setRecordWithStream(true);

        output->toggleStreaming();

        QVERIFY(engine->streaming);
        QVERIFY(engine->recording);
    }

    void recordingGoesToTheEngineWithAFreshFile()
    {
        output->toggleRecording();

        QVERIFY(engine->recording);
        QVERIFY(engine->recordingTarget.path.startsWith(recordingDir.path()));
        QVERIFY(engine->recordingTarget.path.endsWith(QStringLiteral(".mp4")));
    }

    void recordingInAnUnusableFolderIsRefused()
    {
        // Pasta dentro de um arquivo comum: não dá para criar em nenhum sistema (o /dev/null do
        // POSIX vira uma pasta qualquer no Windows).
        QFile blocker(recordingDir.filePath(QStringLiteral("arquivo")));
        QVERIFY(blocker.open(QIODevice::WriteOnly));
        blocker.close();
        recording->update({{QStringLiteral("folder"), blocker.fileName() + QStringLiteral("/4clip")}});
        QSignalSpy failed(output, &OutputController::failed);

        output->toggleRecording();

        QVERIFY(!engine->recording);
        QCOMPARE(failed.size(), 1);
    }

    void stoppingStreamDoesNotNeedDestinations()
    {
        const QString id = addReadyYouTube();
        output->toggleStreaming();
        streaming->removeDestination(id);

        output->toggleStreaming();

        QVERIFY(!engine->streaming);
    }
};

QTEST_GUILESS_MAIN(TestOutputController)
#include "tst_outputcontroller.moc"

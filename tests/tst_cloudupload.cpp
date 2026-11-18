#include "CloudTestRig.h"

#include <QSignalSpy>
#include <QTest>

using namespace take;
using take::test::CloudRig;

namespace {

constexpr int NetworkWaitMs = 10000;

} // namespace

// Regras de quando enviar: desligado não enfileira, transmissão no ar pausa (padrão), a opção
// desligada envia durante a transmissão, a transmissão que começa no meio pausa e retoma de onde
// parou, limite de banda espera o relógio, ISO e replay só com as opções.
class TestCloudUpload : public QObject
{
    Q_OBJECT

private:
    std::unique_ptr<CloudRig> rig;

    QString enqueue(qint64 size, UploadJob::Kind kind = UploadJob::Kind::Program)
    {
        const QString path = rig->makeFile(QStringLiteral("parte-%1.mp4").arg(rig->controller->queue()->jobs().size()), size);
        return rig->controller->enqueue(path, kind, QStringLiteral("Evento")) ? path : QString();
    }

private slots:
    void init()
    {
        rig = std::make_unique<CloudRig>();
        rig->createController();
    }

    void cleanup() { rig.reset(); }

    void disabledUploadQueuesNothing()
    {
        CloudSettings cloud = rig->cloudSettings();
        cloud.enabled = false;
        rig->configure(cloud);
        QVERIFY(enqueue(1000).isEmpty());
        QVERIFY(rig->controller->queue()->jobs().isEmpty());
        QCOMPARE(rig->controller->gate()->reason(), UploadGate::Reason::Disabled);
    }

    void onlyProgramUploadsUnlessIsoAndReplayAreOn()
    {
        CloudSettings cloud = rig->cloudSettings();
        rig->configure(cloud);
        QVERIFY(enqueue(10, UploadJob::Kind::Iso).isEmpty());
        QVERIFY(enqueue(10, UploadJob::Kind::Replay).isEmpty());
        cloud.uploadIso = true;
        cloud.uploadReplay = true;
        rig->configure(cloud);
        QVERIFY(!enqueue(10, UploadJob::Kind::Iso).isEmpty());
        QVERIFY(!enqueue(10, UploadJob::Kind::Replay).isEmpty());
    }

    void sameFileIsQueuedOnce()
    {
        rig->configure(rig->cloudSettings());
        rig->controller->setStreaming(true);
        const QString path = enqueue(10);
        QVERIFY(!rig->controller->enqueue(path, UploadJob::Kind::Program, QStringLiteral("Evento")));
        QCOMPARE(rig->controller->queue()->jobs().size(), 1);
    }

    void waitsForTheStreamToStopByDefault()
    {
        rig->configure(rig->cloudSettings());
        QVERIFY(rig->controller->settings().onlyWhenNotStreaming);
        rig->controller->setStreaming(true);
        QCOMPARE(rig->controller->gate()->reason(), UploadGate::Reason::Streaming);
        enqueue(1000);
        QTest::qWait(100);
        QVERIFY(rig->server.requests.isEmpty());
        QCOMPARE(rig->onlyJob().state, UploadJob::State::Pending);

        rig->controller->setStreaming(false);
        QTRY_COMPARE_WITH_TIMEOUT(rig->onlyJob().state, UploadJob::State::Uploaded, NetworkWaitMs);
    }

    void uploadsDuringTheStreamWhenTheOptionIsOff()
    {
        CloudSettings cloud = rig->cloudSettings();
        cloud.onlyWhenNotStreaming = false;
        rig->configure(cloud);
        rig->controller->setStreaming(true);
        enqueue(1000);
        QTRY_COMPARE_WITH_TIMEOUT(rig->onlyJob().state, UploadJob::State::Uploaded, NetworkWaitMs);
    }

    void streamStartingMidUploadPausesAndResumes()
    {
        rig->configure(rig->cloudSettings());
        rig->server.hangPart = 2;
        const QString path = enqueue(2 * CloudRig::PartSize + 7);
        QTRY_VERIFY_WITH_TIMEOUT(!rig->server.partUploads().isEmpty() && rig->server.partUploads().size() == 2, NetworkWaitMs);

        rig->controller->setStreaming(true);
        QCOMPARE(rig->onlyJob().state, UploadJob::State::Paused);
        QCOMPARE(rig->onlyJob().bytesSent, CloudRig::PartSize);
        rig->server.hangPart = 0;
        QTest::qWait(100);
        QCOMPARE(rig->server.partUploads().size(), 2);

        rig->controller->setStreaming(false);
        QTRY_COMPARE_WITH_TIMEOUT(rig->onlyJob().state, UploadJob::State::Uploaded, NetworkWaitMs);
        QCOMPARE(rig->server.objects.value(rig->onlyJob().location.path).data, CloudRig::contents(path));
    }

    void bandwidthLimitWaitsForTheClock()
    {
        CloudSettings cloud = rig->cloudSettings();
        cloud.bandwidthKbps = 256; // 32 000 bytes/s: cada parte de 64 KiB espera ~2 s
        rig->configure(cloud);
        enqueue(2 * CloudRig::PartSize);
        // A limpeza local de hora em hora é a outra espera.
        QTRY_COMPARE_WITH_TIMEOUT(rig->clock.waiting(), 2, NetworkWaitMs);
        QTest::qWait(50);
        QVERIFY(rig->server.partUploads().isEmpty());

        rig->clock.advance(1100);
        QTRY_COMPARE_WITH_TIMEOUT(rig->server.partUploads().size(), 1, NetworkWaitMs);
        QTRY_COMPARE_WITH_TIMEOUT(rig->clock.waiting(), 2, NetworkWaitMs);
        rig->clock.advance(1000);
        QTest::qWait(50);
        QCOMPARE(rig->server.partUploads().size(), 1);
        rig->clock.advance(1100);
        QTRY_COMPARE_WITH_TIMEOUT(rig->onlyJob().state, UploadJob::State::Uploaded, NetworkWaitMs);
    }

    void settingsStayOnThisComputerAndTheSecretInTheVault()
    {
        rig->configure(rig->cloudSettings());
        rig->settings->sync();
        QCOMPARE(rig->secrets.read(CloudSettingsStore::s3SecretKey()), rig->server.secret);
        QVERIFY(!CloudRig::contents(rig->settings->fileName()).contains(rig->server.secret.toUtf8()));

        const CloudSettings loaded = CloudSettingsStore(rig->settings.get(), &rig->secrets).load();
        QCOMPARE(loaded.s3, rig->controller->settings().s3);
        QVERIFY(loaded.enabled);
        QVERIFY(loaded.onlyWhenNotStreaming);
        QVERIFY(!loaded.deleteLocal.enabled);
    }

    void queueFileNeverHoldsTheSecret()
    {
        rig->configure(rig->cloudSettings());
        enqueue(1000);
        QTRY_COMPARE_WITH_TIMEOUT(rig->onlyJob().state, UploadJob::State::Uploaded, NetworkWaitMs);
        const QByteArray saved = CloudRig::contents(rig->queueFile());
        QVERIFY(saved.contains("uploaded"));
        QVERIFY(!saved.contains(rig->server.secret.toUtf8()));
    }
};

QTEST_GUILESS_MAIN(TestCloudUpload)
#include "tst_cloudupload.moc"

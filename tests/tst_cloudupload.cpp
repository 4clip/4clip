#include "CloudTestRig.h"
#include "PacedBody.h"

#include <QSignalSpy>
#include <QTest>

using namespace fourclip;
using fourclip::test::CloudRig;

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
        const QString path = rig->makeFile(QStringLiteral("parte-%1.mp4").arg(rig->jobs().size()), size);
        return rig->enqueue(path, kind, QStringLiteral("Evento")) ? path : QString();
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
        QVERIFY(rig->jobs().isEmpty());
        QCOMPARE(rig->controller->status(), QStringLiteral("disabled"));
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
        QVERIFY(!rig->enqueue(path, UploadJob::Kind::Program, QStringLiteral("Evento")));
        QCOMPARE(rig->jobs().size(), 1);
    }

    void waitsForTheStreamToStopByDefault()
    {
        rig->configure(rig->cloudSettings());
        QVERIFY(rig->setup->settings().onlyWhenNotStreaming);
        rig->controller->setStreaming(true);
        QCOMPARE(rig->controller->status(), QStringLiteral("streaming"));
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

    // O 4clip abre e o cofre não entrega o segredo (ou o operador o apagou): o que estava na fila
    // espera, sem virar "Falhou" nem gastar tentativas, e sobe quando o destino fica pronto.
    void queueWaitsWhileTheDestinationIsIncomplete()
    {
        rig->configure(rig->cloudSettings());
        rig->controller->setStreaming(true);
        const QString path = enqueue(1000);
        rig->closeApp();
        rig->secrets.remove(CloudSettingsStore::s3SecretKey());
        rig->createController();

        QTest::qWait(100);
        QVERIFY(rig->server.requests.isEmpty());
        QCOMPARE(rig->onlyJob().state, UploadJob::State::Pending);
        QCOMPARE(rig->onlyJob().attempts, 0);

        rig->setup->saveS3Secret(rig->server.secret);
        QTRY_COMPARE_WITH_TIMEOUT(rig->onlyJob().state, UploadJob::State::Uploaded, NetworkWaitMs);
        QCOMPARE(rig->server.objects.value(rig->onlyJob().location.path).data, CloudRig::contents(path));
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

    // O limite vale no fio, não só na média: com o relógio parado sai só a folga de 1 s, e cada
    // passo do relógio libera só a banda daquele passo (mais um bloco pequeno). Antes, cada
    // parte de 64 KiB esperava a vez e saía inteira de uma vez, na velocidade toda do link.
    void bandwidthLimitHoldsOnTheWire()
    {
        constexpr qint64 Rate = 32'000; // 256 kbps
        constexpr qint64 StepMs = 250;
        constexpr qint64 Slack = PacedBody::BlockBytes + 4096; // um bloco e os cabeçalhos
        CloudSettings cloud = rig->cloudSettings();
        cloud.bandwidthKbps = 256;
        rig->configure(cloud);
        enqueue(2 * CloudRig::PartSize);
        QTRY_VERIFY_WITH_TIMEOUT(!rig->server.partUploads().isEmpty() || rig->server.bytesReceived > 2000, NetworkWaitMs);
        QTest::qWait(200);
        qint64 before = rig->server.bytesReceived;
        QVERIFY2(before <= Rate + Slack, qPrintable(QString::number(before)));

        for (int step = 0; step < 40 && rig->onlyJob().state != UploadJob::State::Uploaded; ++step) {
            rig->clock.advance(StepMs);
            QTest::qWait(30);
            const qint64 now = rig->server.bytesReceived;
            QVERIFY2(now - before <= Rate * StepMs / 1000 + Slack, qPrintable(QString::number(now - before)));
            before = now;
        }
        QTRY_COMPARE_WITH_TIMEOUT(rig->onlyJob().state, UploadJob::State::Uploaded, NetworkWaitMs);
    }

    void settingsStayOnThisComputerAndTheSecretInTheVault()
    {
        rig->configure(rig->cloudSettings());
        rig->settings->sync();
        QCOMPARE(rig->secrets.read(CloudSettingsStore::s3SecretKey()), rig->server.secret);
        QVERIFY(!CloudRig::contents(rig->settings->fileName()).contains(rig->server.secret.toUtf8()));

        const CloudSettings loaded = CloudSettingsStore(rig->settings.get(), &rig->secrets).load();
        QCOMPARE(loaded.s3, rig->setup->settings().s3);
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

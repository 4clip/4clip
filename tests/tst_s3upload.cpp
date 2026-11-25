#include "CloudTestRig.h"
#include "UploadQueueStore.h"

#include <QSignalSpy>
#include <QTest>

using namespace fourclip;
using fourclip::test::CloudRig;

namespace {

constexpr int NetworkWaitMs = 10000;
const QString Preset = QStringLiteral("Evento de domingo");
const QString ExpectedKey = QStringLiteral("Evento de domingo/2026-11-15/Gravação 1.mp4");

} // namespace

// Envio multipart de verdade contra um S3 falso em 127.0.0.1: assinatura, partes com
// Content-MD5, conclusão conferida por HEAD, falha no meio, retomada por ListParts (também
// depois de fechar o app), sessão que sumiu e arquivo que sumiu.
class TestS3Upload : public QObject
{
    Q_OBJECT

private:
    std::unique_ptr<CloudRig> rig;

    QString startUpload(qint64 size)
    {
        const QString path = rig->makeFile(QStringLiteral("Gravação 1.mp4"), size);
        rig->configure(rig->cloudSettings());
        if (!rig->enqueue(path, UploadJob::Kind::Program, Preset))
            return {};
        return path;
    }

    void waitUploaded() const
    {
        QTRY_COMPARE_WITH_TIMEOUT(rig->onlyJob().state, UploadJob::State::Uploaded, NetworkWaitMs);
    }

    // Espera a próxima tentativa ficar agendada (a limpeza local de hora em hora é a outra
    // espera) e avança o relógio até ela.
    void advanceToTheNextAttempt(qint64 delayMs = UploadJob::retryDelayMs(1)) const
    {
        QTRY_COMPARE_WITH_TIMEOUT(rig->clock.waiting(), 2, NetworkWaitMs);
        rig->clock.advance(delayMs);
    }

    int uploadsOfPart(int number) const
    {
        const auto parts = rig->server.partUploads();
        return static_cast<int>(std::count_if(parts.cbegin(), parts.cend(), [&](const auto &request) {
            return request.query.queryItemValue(QStringLiteral("partNumber")).toInt() == number;
        }));
    }

private slots:
    void init()
    {
        rig = std::make_unique<CloudRig>();
        QVERIFY(rig->server.isListening());
        rig->createController();
    }

    void cleanup() { rig.reset(); }

    void uploadsInPartsAndVerifiesTheResult()
    {
        QSignalSpy uploaded(rig->controller.get(), &CloudUploadController::uploaded);
        const QString path = startUpload(2 * CloudRig::PartSize + 1000);
        QVERIFY(!path.isEmpty());
        waitUploaded();

        QCOMPARE(rig->server.badSignatures, 0);
        QVERIFY(rig->server.objects.contains(ExpectedKey));
        QCOMPARE(rig->server.objects.value(ExpectedKey).data, CloudRig::contents(path));
        QCOMPARE(rig->server.objects.value(ExpectedKey).contentType, QByteArray("video/mp4"));
        QCOMPARE(rig->server.partUploads().size(), 3);
        for (const auto &part : rig->server.partUploads())
            QVERIFY(!part.headers.value("content-md5").isEmpty());
        QCOMPARE(rig->server.requestsOf("HEAD", {}).size(), 1);

        const UploadJob job = rig->onlyJob();
        QCOMPARE(uploaded.size(), 1);
        QCOMPARE(uploaded.first().first().value<UploadJob>().id, job.id);
        QCOMPARE(job.bytesSent, job.size);
        QCOMPARE(job.location.provider, QStringLiteral("s3"));
        QCOMPARE(job.location.container, rig->server.bucket);
        QCOMPARE(job.location.path, ExpectedKey);
        QCOMPARE(job.confirmedAt, rig->clock.now());
        QVERIFY(job.location.link.isEmpty()); // balde privado: nada para abrir no navegador
        QVERIFY(QFile::exists(path)); // apagar local é opção, desligada por padrão
    }

    void retriesAfterAFailureAndResumesWithListParts()
    {
        rig->server.failPart = 3;
        rig->server.listPageSize = 1; // ListParts em duas páginas
        startUpload(3 * CloudRig::PartSize);
        QTRY_COMPARE_WITH_TIMEOUT(rig->onlyJob().attempts, 1, NetworkWaitMs);

        UploadJob job = rig->onlyJob();
        QCOMPARE(job.state, UploadJob::State::Paused);
        QCOMPARE(job.bytesSent, 2 * CloudRig::PartSize);
        QVERIFY(!job.error.isEmpty());
        QCOMPARE(job.nextAttemptAt, rig->clock.now().addSecs(30));

        rig->clock.advance(29'000);
        QTest::qWait(50);
        QCOMPARE(rig->onlyJob().state, UploadJob::State::Paused);
        rig->clock.advance(1'000);
        waitUploaded();

        QCOMPARE(rig->server.requestsOf("GET", QStringLiteral("uploadId")).size(), 2);
        QCOMPARE(uploadsOfPart(1), 1);
        QCOMPARE(uploadsOfPart(2), 1);
        QCOMPARE(uploadsOfPart(3), 2);
        QCOMPARE(rig->onlyJob().attempts, 0);
        QCOMPARE(rig->server.badSignatures, 0);
    }

    void resumesAfterTheAppIsClosedMidUpload()
    {
        rig->server.hangPart = 2;
        const QString path = startUpload(2 * CloudRig::PartSize + 10);
        QTRY_COMPARE_WITH_TIMEOUT(uploadsOfPart(2), 1, NetworkWaitMs);
        rig->closeApp(); // fechar o app no meio da parte 2

        const QList<UploadJob> saved = UploadQueueStore(rig->queueFile()).load();
        QCOMPARE(saved.size(), 1);
        QCOMPARE(saved.first().bytesSent, CloudRig::PartSize);
        QVERIFY(!saved.first().resumeState.value(QStringLiteral("uploadId")).toString().isEmpty());

        rig->server.hangPart = 0;
        rig->createController(); // retoma sozinho: envio ligado neste computador
        waitUploaded();
        QCOMPARE(rig->server.requestsOf("POST", QStringLiteral("uploads")).size(), 1);
        QCOMPARE(uploadsOfPart(1), 1);
        QCOMPARE(rig->server.objects.value(ExpectedKey).data, CloudRig::contents(path));
    }

    void restartsWhenTheUploadVanishedFromTheServer()
    {
        const QString path = rig->makeFile(QStringLiteral("Gravação 1.mp4"), CloudRig::PartSize + 5);
        UploadJob job = UploadJob::create(path, CloudRig::PartSize + 5, UploadJob::Kind::Program, QStringLiteral("s3"));
        job.state = UploadJob::State::Paused;
        job.presetName = Preset;
        job.recordedAt = rig->clock.now();
        job.bytesSent = CloudRig::PartSize;
        job.resumeState = QJsonObject {{QStringLiteral("key"), ExpectedKey}, {QStringLiteral("uploadId"), QStringLiteral("sumiu")},
            {QStringLiteral("partSize"), CloudRig::PartSize}};
        rig->closeApp();
        QVERIFY(UploadQueueStore(rig->queueFile()).save({job}));
        rig->createController();
        rig->configure(rig->cloudSettings());

        waitUploaded();
        QCOMPARE(rig->server.requestsOf("POST", QStringLiteral("uploads")).size(), 1);
        QCOMPARE(rig->server.objects.value(ExpectedKey).data, CloudRig::contents(path));
    }

    void failsClearlyWhenTheFileIsGone()
    {
        QSignalSpy failed(rig->controller.get(), &CloudUploadController::uploadFailed);
        rig->controller->setStreaming(true);
        const QString path = startUpload(1000);
        QVERIFY(QFile::remove(path));
        rig->controller->setStreaming(false);
        QTRY_COMPARE_WITH_TIMEOUT(rig->onlyJob().state, UploadJob::State::Failed, NetworkWaitMs);
        QVERIFY(rig->onlyJob().error.text().contains(QStringLiteral("não existe")));
        QCOMPARE(failed.size(), 1);
        QVERIFY(rig->server.requests.isEmpty());
    }

    // Cada recomeço reenvia o arquivo inteiro: o primeiro vai na hora, o segundo espera e depois
    // disso é falha (antes eram 6 envios completos seguidos).
    void sizeMismatchAfterCompleteIsNeverConfirmed()
    {
        rig->server.corruptSizeBy = 1;
        startUpload(1000);
        QTRY_COMPARE_WITH_TIMEOUT(rig->server.requestsOf("HEAD", {}).size(), 2, NetworkWaitMs);
        QTRY_COMPARE_WITH_TIMEOUT(rig->onlyJob().restarts, 2, NetworkWaitMs);
        QCOMPARE(rig->onlyJob().state, UploadJob::State::Pending);
        QCOMPARE(rig->onlyJob().nextAttemptAt, rig->clock.now().addMSecs(UploadJob::retryDelayMs(1)));
        QTest::qWait(50);
        QCOMPARE(rig->server.requestsOf("HEAD", {}).size(), 2);

        advanceToTheNextAttempt();
        QTRY_COMPARE_WITH_TIMEOUT(rig->onlyJob().state, UploadJob::State::Failed, NetworkWaitMs);
        QVERIFY(rig->onlyJob().error.text().contains(QStringLiteral("não confere")));
        QCOMPARE(rig->server.requestsOf("HEAD", {}).size(), UploadJob::MaxAutomaticRestarts + 1);
        QVERIFY(!rig->onlyJob().confirmedAt.isValid());
    }

    void retryAfterFailureStartsAgain()
    {
        rig->server.corruptSizeBy = 1;
        startUpload(1000);
        QTRY_COMPARE_WITH_TIMEOUT(rig->onlyJob().restarts, 2, NetworkWaitMs);
        advanceToTheNextAttempt();
        QTRY_COMPARE_WITH_TIMEOUT(rig->onlyJob().state, UploadJob::State::Failed, NetworkWaitMs);
        rig->server.corruptSizeBy = 0;
        rig->controller->retry(rig->onlyJob().id);
        waitUploaded();
    }

    void removingAJobAbortsTheSessionOnTheServer()
    {
        rig->server.hangPart = 2;
        startUpload(2 * CloudRig::PartSize);
        QTRY_COMPARE_WITH_TIMEOUT(uploadsOfPart(2), 1, NetworkWaitMs);
        QCOMPARE(rig->server.uploads.size(), 1);
        rig->controller->remove(rig->onlyJob().id);
        QVERIFY(rig->jobs().isEmpty());
        QTRY_VERIFY_WITH_TIMEOUT(rig->server.uploads.isEmpty(), NetworkWaitMs);
    }

    // Rede instável num arquivo grande: cada queda é uma tentativa, mas entre elas o envio avança.
    // O progresso zera a conta, então ele não desiste com quase tudo enviado.
    void progressBetweenFailuresResetsTheAttempts()
    {
        rig->server.failParts = {2, 3, 4, 5, 6, 7, 8};
        startUpload(8 * CloudRig::PartSize);
        for (int drop = 1; drop <= 7; ++drop) {
            QTRY_COMPARE_WITH_TIMEOUT(rig->server.partUploads().size(), 2 * drop, NetworkWaitMs);
            QTRY_COMPARE_WITH_TIMEOUT(rig->onlyJob().attempts, 1, NetworkWaitMs);
            QCOMPARE(rig->onlyJob().state, UploadJob::State::Paused);
            advanceToTheNextAttempt();
        }
        waitUploaded();
        QCOMPARE(rig->onlyJob().attempts, 0);
    }

    // O QTimer "coarse" dispara a espera de 30 s um pouco antes: a próxima tentativa é agendada
    // de novo, e não esquecida.
    void aWakeUpThatFiresEarlyIsScheduledAgain()
    {
        rig->clock.earlyMs = 1400;
        rig->server.failPart = 1;
        startUpload(1000);
        QTRY_COMPARE_WITH_TIMEOUT(rig->onlyJob().attempts, 1, NetworkWaitMs);
        advanceToTheNextAttempt(UploadJob::retryDelayMs(1) - rig->clock.earlyMs);
        QTest::qWait(50);
        QCOMPARE(rig->onlyJob().state, UploadJob::State::Pending); // cedo demais: espera mais
        rig->clock.advance(rig->clock.earlyMs);
        waitUploaded();
    }

    // O S3 pode responder 200 com <Error>InternalError</Error> no Complete: é passageiro.
    void transientErrorInTheCompleteBodyIsRetried()
    {
        rig->server.completeErrorCode = "InternalError";
        startUpload(1000);
        QTRY_COMPARE_WITH_TIMEOUT(rig->onlyJob().attempts, 1, NetworkWaitMs);
        QVERIFY(rig->onlyJob().state != UploadJob::State::Failed);
        advanceToTheNextAttempt();
        waitUploaded();
    }

    void requestTimeoutIsRetried()
    {
        rig->server.completeErrorCode = "RequestTimeout";
        startUpload(1000);
        QTRY_COMPARE_WITH_TIMEOUT(rig->onlyJob().attempts, 1, NetworkWaitMs);
        advanceToTheNextAttempt();
        waitUploaded();
    }

    // Relógio do computador uma hora atrás: o servidor recusa (RequestTimeTooSkewed) e manda a
    // hora dele; a tentativa seguinte assina com a hora certa.
    void clockSkewIsCorrectedAndRetried()
    {
        rig->server.serverNow = rig->clock.now().addSecs(3600);
        startUpload(1000);
        QTRY_COMPARE_WITH_TIMEOUT(rig->onlyJob().attempts, 1, NetworkWaitMs);
        QVERIFY(rig->onlyJob().state != UploadJob::State::Failed);
        advanceToTheNextAttempt();
        rig->server.serverNow = rig->clock.now().addSecs(3600);
        waitUploaded();
    }

    // Chave só de escrita (comum no B2 e no R2): sem ListParts, a retomada segue com as partes
    // guardadas na fila.
    void resumesWithTheSavedPartsWhenListPartsIsDenied()
    {
        rig->server.denyListParts = true;
        rig->server.failPart = 3;
        const QString path = startUpload(3 * CloudRig::PartSize);
        QTRY_COMPARE_WITH_TIMEOUT(rig->onlyJob().attempts, 1, NetworkWaitMs);
        advanceToTheNextAttempt();
        waitUploaded();
        QCOMPARE(uploadsOfPart(1), 1);
        QCOMPARE(uploadsOfPart(3), 2);
        QCOMPARE(rig->server.objects.value(ExpectedKey).data, CloudRig::contents(path));
    }

    // O S3 de verdade mantém a conexão aberta: o HEAD da conferência não pode ficar esperando
    // um corpo que não vem (o pedido parava até o tempo esgotar, 60 s).
    void verifyingHeadWorksOnAKeptAliveConnection()
    {
        rig->server.keepAlive = true;
        startUpload(2 * CloudRig::PartSize);
        QTRY_COMPARE_WITH_TIMEOUT(rig->onlyJob().state, UploadJob::State::Uploaded, 5000);
        QCOMPARE(rig->server.requestsOf("HEAD", {}).size(), 1);
    }

    // A gravação ainda escrevia o fim do arquivo quando o envio começou: antes de concluir, o
    // 4clip confere de novo e recomeça com o tamanho novo, sem marcar uma cópia truncada.
    void fileThatGrowsDuringTheUploadStartsOver()
    {
        const QString path = rig->makeFile(QStringLiteral("Gravação 1.mp4"), 2 * CloudRig::PartSize);
        bool grown = false;
        rig->server.onRequest = [&](const fourclip::test::FakeS3Server::Request &request) {
            if (grown || request.query.queryItemValue(QStringLiteral("partNumber")) != QStringLiteral("1"))
                return;
            grown = true;
            QFile file(path);
            if (file.open(QIODevice::Append))
                file.write(QByteArray(1000, 'x'));
        };
        rig->configure(rig->cloudSettings());
        QVERIFY(rig->enqueue(path, UploadJob::Kind::Program, Preset));
        waitUploaded();
        QCOMPARE(rig->onlyJob().size, 2 * CloudRig::PartSize + 1000);
        QCOMPARE(rig->server.objects.value(ExpectedKey).data, CloudRig::contents(path));
        QTRY_VERIFY_WITH_TIMEOUT(rig->server.uploads.isEmpty(), NetworkWaitMs); // a sessão velha foi abortada
    }

    // Pausar o envio (transmissão no ar) não derruba o "Testar conexão" que corre junto.
    void pausingTheUploadKeepsTheConnectionTest()
    {
        QSignalSpy tested(rig->setup.get(), &CloudSettingsController::connectionTested);
        rig->server.hangPart = 2;
        startUpload(2 * CloudRig::PartSize);
        QTRY_COMPARE_WITH_TIMEOUT(uploadsOfPart(2), 1, NetworkWaitMs);
        rig->server.holdBucketList = true;
        rig->setup->testConnection();
        QTRY_COMPARE_WITH_TIMEOUT(rig->server.heldCount(), 1, NetworkWaitMs);
        rig->controller->setStreaming(true);
        QCOMPARE(rig->onlyJob().state, UploadJob::State::Paused);
        rig->server.releaseHeld();
        QTRY_COMPARE_WITH_TIMEOUT(tested.size(), 1, NetworkWaitMs);
        QCOMPARE(tested.first().first().toBool(), true);
    }

    // Tirar um arquivo da fila desiste da sessão no servidor; o próximo envio pausado não
    // cancela esse pedido (as partes órfãs ficariam cobradas no balde).
    void pausingTheNextUploadKeepsTheAbortOfARemovedOne()
    {
        rig->server.hangPart = 2;
        startUpload(2 * CloudRig::PartSize);
        QTRY_COMPARE_WITH_TIMEOUT(uploadsOfPart(2), 1, NetworkWaitMs);
        const QString other = rig->makeFile(QStringLiteral("Gravação 2.mp4"), 2 * CloudRig::PartSize);
        QVERIFY(rig->enqueue(other, UploadJob::Kind::Program, Preset));
        rig->server.holdAborts = true;
        rig->controller->remove(rig->onlyJob().id);
        QTRY_COMPARE_WITH_TIMEOUT(rig->server.heldCount(), 1, NetworkWaitMs);
        QTRY_COMPARE_WITH_TIMEOUT(uploadsOfPart(2), 2, NetworkWaitMs); // o segundo arquivo parado na parte 2
        rig->controller->setStreaming(true);
        rig->server.releaseHeld();
        QTRY_COMPARE_WITH_TIMEOUT(rig->server.uploads.size(), 1, NetworkWaitMs); // só a do envio pausado
    }

    void testsTheConnection()
    {
        QSignalSpy tested(rig->setup.get(), &CloudSettingsController::connectionTested);
        rig->configure(rig->cloudSettings());
        rig->setup->testConnection();
        QTRY_COMPARE_WITH_TIMEOUT(tested.size(), 1, NetworkWaitMs);
        QCOMPARE(tested.first().first().toBool(), true);

        rig->setup->saveS3Secret(QStringLiteral("errado"));
        rig->setup->testConnection();
        QTRY_COMPARE_WITH_TIMEOUT(tested.size(), 2, NetworkWaitMs);
        QCOMPARE(tested.last().first().toBool(), false);
        QVERIFY(tested.last().last().toString().contains(QStringLiteral("403")));
    }

    void incompleteSettingsFailWithAClearMessage()
    {
        QSignalSpy tested(rig->setup.get(), &CloudSettingsController::connectionTested);
        CloudSettings cloud = rig->cloudSettings();
        cloud.s3.bucket.clear();
        rig->configure(cloud);
        rig->setup->testConnection();
        QTRY_COMPARE_WITH_TIMEOUT(tested.size(), 1, NetworkWaitMs);
        QVERIFY(tested.first().last().toString().contains(QStringLiteral("balde")));
        QVERIFY(rig->server.requests.isEmpty());
    }
};

QTEST_GUILESS_MAIN(TestS3Upload)
#include "tst_s3upload.moc"

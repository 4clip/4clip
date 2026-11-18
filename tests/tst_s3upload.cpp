#include "CloudTestRig.h"
#include "UploadQueueStore.h"

#include <QSignalSpy>
#include <QTest>

using namespace take;
using take::test::CloudRig;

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
        if (!rig->controller->enqueue(path, UploadJob::Kind::Program, Preset))
            return {};
        return path;
    }

    void waitUploaded() const
    {
        QTRY_COMPARE_WITH_TIMEOUT(rig->onlyJob().state, UploadJob::State::Uploaded, NetworkWaitMs);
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
        QCOMPARE(uploaded.first().first().toString(), job.id);
        QCOMPARE(job.bytesSent, job.size);
        QCOMPARE(job.location.provider, QStringLiteral("s3"));
        QCOMPARE(job.location.container, rig->server.bucket);
        QCOMPARE(job.location.path, ExpectedKey);
        QCOMPARE(job.confirmedAt, rig->clock.now());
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
        rig->controller.reset(); // fechar o app no meio da parte 2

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
        rig->controller.reset();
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
        QVERIFY(rig->onlyJob().error.contains(QStringLiteral("não existe")));
        QCOMPARE(failed.size(), 1);
        QVERIFY(rig->server.requests.isEmpty());
    }

    void sizeMismatchAfterCompleteIsNeverConfirmed()
    {
        rig->server.corruptSizeBy = 1;
        startUpload(1000);
        QTRY_COMPARE_WITH_TIMEOUT(rig->onlyJob().state, UploadJob::State::Failed, NetworkWaitMs);
        QVERIFY(rig->onlyJob().error.contains(QStringLiteral("não confere")));
        QCOMPARE(rig->server.requestsOf("HEAD", {}).size(), UploadJob::MaxAutomaticAttempts);
        QVERIFY(!rig->onlyJob().confirmedAt.isValid());
    }

    void retryAfterFailureStartsAgain()
    {
        rig->server.corruptSizeBy = 1;
        startUpload(1000);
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
        QVERIFY(rig->controller->queue()->jobs().isEmpty());
        QTRY_VERIFY_WITH_TIMEOUT(rig->server.uploads.isEmpty(), NetworkWaitMs);
    }

    void testsTheConnection()
    {
        QSignalSpy tested(rig->controller.get(), &CloudUploadController::connectionTested);
        rig->configure(rig->cloudSettings());
        rig->controller->testConnection();
        QTRY_COMPARE_WITH_TIMEOUT(tested.size(), 1, NetworkWaitMs);
        QCOMPARE(tested.first().first().toBool(), true);

        rig->controller->setS3Secret(QStringLiteral("errado"));
        rig->controller->testConnection();
        QTRY_COMPARE_WITH_TIMEOUT(tested.size(), 2, NetworkWaitMs);
        QCOMPARE(tested.last().first().toBool(), false);
        QVERIFY(tested.last().last().toString().contains(QStringLiteral("403")));
    }

    void incompleteSettingsFailWithAClearMessage()
    {
        QSignalSpy tested(rig->controller.get(), &CloudUploadController::connectionTested);
        CloudSettings cloud = rig->cloudSettings();
        cloud.s3.bucket.clear();
        rig->configure(cloud);
        rig->controller->testConnection();
        QTRY_COMPARE_WITH_TIMEOUT(tested.size(), 1, NetworkWaitMs);
        QVERIFY(tested.first().last().toString().contains(QStringLiteral("balde")));
        QVERIFY(rig->server.requests.isEmpty());
    }
};

QTEST_GUILESS_MAIN(TestS3Upload)
#include "tst_s3upload.moc"

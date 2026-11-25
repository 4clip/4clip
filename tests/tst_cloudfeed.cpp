#include "CloudTestRig.h"
#include "CloudUploadFeed.h"
#include "CloudWebhookEvents.h"
#include "FakeEngine.h"
#include "InputModel.h"
#include "MultiCorderController.h"
#include "OutputController.h"
#include "ProjectSerializer.h"
#include "RecordingController.h"
#include "SimulatedEngine.h"
#include "StreamingController.h"
#include "UploadQueueModel.h"
#include "WebhookController.h"
#include "WebhookEvents.h"
#include "WebhookTestSupport.h"

#include <QJsonDocument>
#include <QSignalSpy>
#include <QTest>

using namespace fourclip;
using fourclip::test::CloudRig;
using fourclip::test::FakeEngine;
using fourclip::test::FakeWebhookScheduler;
using fourclip::test::LocalHttpServer;

namespace {

constexpr int NetworkWaitMs = 10000;

Input camera(InputId id, const QString &name)
{
    Input input;
    input.id = id;
    input.name = name;
    input.kind = InputKind::Camera;
    input.detail = InputKind::displayName(InputKind::Camera);
    return input;
}

RecordingTarget target(const QString &path)
{
    RecordingTarget result;
    result.path = path;
    return result;
}

} // namespace

// O envio para a nuvem ligado ao resto do 4clip (FakeEngine e os controladores de verdade): parte
// fechada da gravação entra na fila, o último arquivo ao parar, ISO e replay pelas opções,
// transmissão no ar pausa e retoma, destino escolhido pelo preset, avisos (notice e webhooks
// recording.uploaded / recording.upload_failed) e a lista da tela.
class TestCloudFeed : public QObject
{
    Q_OBJECT

private:
    std::unique_ptr<CloudRig> rig;
    FakeEngine *engine = nullptr;
    InputModel *inputs = nullptr;
    MemorySecretStore streamSecrets;
    StreamingController *streaming = nullptr;
    RecordingController *recording = nullptr;
    OutputController *output = nullptr;
    MultiCorderController *multiCorder = nullptr;
    CloudUploadFeed *feed = nullptr;

    CloudUploadController *cloud() const { return rig->controller.get(); }
    QString problemHere() const
    {
        return rig->setup->destinationProblems().value(rig->setup->settings().destinationId).toString();
    }
    QList<UploadJob> jobs() const { return rig->jobs(); }

    void createFeed()
    {
        feed = new CloudUploadFeed({engine, output, multiCorder, recording, cloud()}, this);
    }

    void setStreaming(bool on)
    {
        engine->setStreaming(on); // o FakeEngine confirma; o OutputController segue
        QCOMPARE(output->streaming(), on);
    }

    void waitUploaded(int count)
    {
        const auto uploaded = [this] {
            const QList<UploadJob> all = jobs();
            return std::count_if(all.cbegin(), all.cend(),
                [](const UploadJob &job) { return job.state == UploadJob::State::Uploaded; });
        };
        QTRY_COMPARE_WITH_TIMEOUT(uploaded(), qsizetype(count), NetworkWaitMs);
    }

private slots:
    void init()
    {
        rig = std::make_unique<CloudRig>();
        rig->createController();
        rig->configure(rig->cloudSettings());
        engine = new FakeEngine(this);
        inputs = new InputModel(this);
        inputs->setInputs({camera(1, QStringLiteral("Câmera Púlpito")), camera(2, QStringLiteral("Câmera Geral"))});
        streaming = new StreamingController(&streamSecrets, keepChosenMix, this);
        recording = new RecordingController([] { return QStringLiteral("Evento de domingo"); }, {},
                                            keepChosenMix, this);
        recording->update({{QStringLiteral("folder"), rig->dir.path()}});
        output = new OutputController(engine, streaming, recording, this);
        multiCorder = new MultiCorderController({engine, inputs, recording, output}, this);
        createFeed();
    }

    void cleanup()
    {
        delete feed;
        delete multiCorder;
        delete output;
        delete recording;
        delete streaming;
        delete inputs;
        delete engine;
        rig.reset();
    }

    // --- Motor ---

    void simulatedEngineClosesTheFileWhenRecordingStops()
    {
        SimulatedEngine simulated;
        QSignalSpy closed(&simulated, &Engine::recordingFileClosed);
        simulated.setRecordingTarget(target(QStringLiteral("/gravações/evento.mp4")));
        simulated.setRecording(false); // nada gravando: nada fechou
        QCOMPARE(closed.size(), 0);
        simulated.setRecording(true);
        simulated.setRecording(false);
        QCOMPARE(closed.size(), 1);
        QCOMPARE(closed.first().first().toString(), QStringLiteral("/gravações/evento.mp4"));
    }

    // --- Program ---

    void closedPartGoesToTheQueueWithThePreset()
    {
        const QString part = rig->makeFile(QStringLiteral("parte1.mp4"), 1000);
        engine->closeRecordingPart(part);
        QCOMPARE(jobs().size(), 1);
        QCOMPARE(jobs().first().kind, UploadJob::Kind::Program);
        QCOMPARE(jobs().first().presetName, QStringLiteral("Evento de domingo"));
        QCOMPARE(jobs().first().destinationId, QStringLiteral("s3"));
        waitUploaded(1);
        QVERIFY(rig->server.objects.value(jobs().first().location.path).data == CloudRig::contents(part));
        QVERIFY(jobs().first().location.path.startsWith(QStringLiteral("Evento de domingo/2026-11-15/")));
    }

    void lastFileGoesToTheQueueWhenRecordingStops()
    {
        const QString last = rig->makeFile(QStringLiteral("ultima.mp4"), 500);
        engine->setRecordingTarget(target(last));
        engine->setRecording(true);
        QVERIFY(jobs().isEmpty());
        engine->setRecording(false);
        QCOMPARE(jobs().size(), 1);
        QCOMPARE(jobs().first().filePath, QFileInfo(last).absoluteFilePath());
    }

    // Encoder ou disco falhou no meio: o arquivo que ficou (fragmentado, ainda aproveitável)
    // sobe como o ISO que para com erro. Arquivo vazio não sobe.
    void recordingThatStopsWithAnErrorStillUploadsTheFile()
    {
        const QString last = rig->makeFile(QStringLiteral("falhou-no-meio.mp4"), 500);
        engine->setRecordingTarget(target(last));
        engine->setRecording(true);
        engine->failRecording(QStringLiteral("O encoder parou."));
        QCOMPARE(jobs().size(), 1);
        QCOMPARE(jobs().first().filePath, QFileInfo(last).absoluteFilePath());
        waitUploaded(1);

        const QString empty = rig->makeFile(QStringLiteral("vazio.mp4"), 0);
        engine->setRecordingTarget(target(empty));
        engine->setRecording(true);
        engine->failRecording(QStringLiteral("O disco encheu."));
        QCOMPARE(jobs().size(), 1);
    }

    void missingFileAndDisabledUploadAreIgnored()
    {
        engine->closeRecordingPart(rig->dir.filePath(QStringLiteral("nao-existe.mp4")));
        CloudSettings off = rig->cloudSettings();
        off.enabled = false;
        rig->configure(off);
        engine->closeRecordingPart(rig->makeFile(QStringLiteral("parte.mp4"), 10));
        QVERIFY(jobs().isEmpty());
    }

    void unconfiguredDestinationQueuesNothing()
    {
        CloudSettings cloud = rig->cloudSettings();
        cloud.s3.bucket.clear();
        rig->configure(cloud);
        QVERIFY(!problemHere().isEmpty());
        engine->closeRecordingPart(rig->makeFile(QStringLiteral("parte.mp4"), 10));
        QVERIFY(jobs().isEmpty());
    }

    // --- ISO e replay ---

    void isoFilesGoOnlyWithTheOption()
    {
        multiCorder->setMarked(1, true);
        multiCorder->setMarked(2, true);
        for (bool uploadIso : {false, true}) {
            CloudSettings cloud = rig->cloudSettings();
            cloud.uploadIso = uploadIso;
            rig->configure(cloud);
            multiCorder->start();
            QVERIFY(multiCorder->active());
            for (const IsoTarget &target : engine->isoStarts.last().first)
                QVERIFY(!rig->makeFile(QFileInfo(target.path).fileName(), 100).isEmpty());
            multiCorder->stop();
            QVERIFY(!multiCorder->active());
            QCOMPARE(jobs().size(), uploadIso ? 2 : 0);
        }
        for (const UploadJob &job : jobs())
            QCOMPARE(job.kind, UploadJob::Kind::Iso);
    }

    void replayGoesOnlyWithTheOption()
    {
        const QString replay = rig->makeFile(QStringLiteral("replay_001.mp4"), 100);
        emit engine->replaySaved(replay);
        QVERIFY(jobs().isEmpty());
        CloudSettings cloud = rig->cloudSettings();
        cloud.uploadReplay = true;
        rig->configure(cloud);
        emit engine->replaySaved(replay);
        QCOMPARE(jobs().size(), 1);
        QCOMPARE(jobs().first().kind, UploadJob::Kind::Replay);
    }

    // --- Transmissão ---

    void waitsWhileStreamingAndSendsWhenItStops()
    {
        setStreaming(true);
        QCOMPARE(rig->controller->status(), QStringLiteral("streaming"));
        engine->closeRecordingPart(rig->makeFile(QStringLiteral("parte.mp4"), 3 * CloudRig::PartSize));
        QTest::qWait(100);
        QVERIFY(rig->server.requests.isEmpty());
        setStreaming(false);
        QCOMPARE(rig->controller->status(), QStringLiteral("ready"));
        waitUploaded(1);
    }

    void streamThatStartsMidUploadPausesIt()
    {
        engine->closeRecordingPart(rig->makeFile(QStringLiteral("grande.mp4"), 6 * CloudRig::PartSize));
        QTRY_VERIFY_WITH_TIMEOUT(!rig->server.partUploads().isEmpty(), NetworkWaitMs);
        setStreaming(true);
        QTRY_COMPARE_WITH_TIMEOUT(jobs().first().state, UploadJob::State::Paused, NetworkWaitMs);
        setStreaming(false);
        waitUploaded(1);
    }

    void feedFollowsAStreamAlreadyOnAir()
    {
        delete feed;
        setStreaming(true);
        rig->controller->setStreaming(false);
        createFeed();
        QCOMPARE(rig->controller->status(), QStringLiteral("streaming"));
    }

    void operatorPausesAndResumes()
    {
        QSignalSpy status(rig->controller.get(), &CloudUploadController::statusChanged);
        QSignalSpy paused(rig->controller.get(), &CloudUploadController::pausedChanged);
        rig->controller->pause();
        rig->controller->pause(); // já pausado: nada muda
        QVERIFY(rig->controller->paused());
        QCOMPARE(rig->controller->status(), QStringLiteral("paused"));
        QCOMPARE(status.size(), 1);
        QCOMPARE(paused.size(), 1);
        engine->closeRecordingPart(rig->makeFile(QStringLiteral("parte.mp4"), 100));
        QTest::qWait(100);
        QVERIFY(rig->server.requests.isEmpty());
        rig->controller->resume();
        QCOMPARE(status.size(), 2);
        waitUploaded(1);
    }

    // --- Preset ---

    void presetCanChooseNotToUpload()
    {
        recording->update({{QStringLiteral("cloudDestination"), QStringLiteral("none")}});
        engine->closeRecordingPart(rig->makeFile(QStringLiteral("parte.mp4"), 10));
        QVERIFY(jobs().isEmpty());
    }

    void presetDestinationOverridesThisComputer()
    {
        CloudSettings cloud = rig->cloudSettings();
        cloud.destinationId = CloudSettings::driveId(); // computador manda para o Drive (sem conta)
        rig->configure(cloud);
        engine->closeRecordingPart(rig->makeFile(QStringLiteral("a.mp4"), 10));
        QVERIFY(jobs().isEmpty()); // Drive sem conta conectada: não está pronto
        // A tela mostra o que falta em cada destino (o do preset pode não ser o deste computador).
        const QVariantMap problems = rig->setup->destinationProblems();
        QVERIFY(!problems.value(CloudSettings::driveId()).toString().isEmpty());
        QVERIFY(problems.value(CloudSettings::s3Id()).toString().isEmpty());
        recording->update({{QStringLiteral("cloudDestination"), QStringLiteral("s3")}});
        engine->closeRecordingPart(rig->makeFile(QStringLiteral("b.mp4"), 10));
        QCOMPARE(jobs().size(), 1);
        QCOMPARE(jobs().first().destinationId, QStringLiteral("s3"));
    }

    void presetDestinationIsSavedAndOldPresetsStillOpen()
    {
        RecordingSettings settings;
        QVERIFY(!settings.toMap().contains(QStringLiteral("cloudDestination"))); // preset igual ao antigo
        QVERIFY(RecordingSettings::fromMap({}).cloudDestination.isEmpty());
        // Id desconhecido (vindo da tela ou de um .4clip editado à mão) volta ao do computador.
        QVERIFY(RecordingSettings::fromMap({{QStringLiteral("cloudDestination"), QStringLiteral("ftp")}})
                    .cloudDestination.isEmpty());
        settings.cloudDestination = QStringLiteral("drive");
        Project project;
        project.name = QStringLiteral("Evento");
        project.recording = settings;
        Project loaded;
        QString error;
        QVERIFY2(ProjectSerializer::fromJson(ProjectSerializer::toJson(project), &loaded, &error), qPrintable(error));
        QCOMPARE(loaded.recording.cloudDestination, QStringLiteral("drive"));
    }

    // --- Avisos ---

    void noticeWhenUploadedAndWhenItGivesUp()
    {
        QSignalSpy notices(rig->controller.get(), &CloudUploadController::notice);
        engine->closeRecordingPart(rig->makeFile(QStringLiteral("evento-ok.mp4"), 10));
        waitUploaded(1);
        QCOMPARE(notices.size(), 1);
        QVERIFY(notices.first().first().toString().contains(QStringLiteral("evento-ok.mp4")));

        rig->setup->saveS3Secret(QStringLiteral("segredo errado")); // 403: não se resolve sozinho
        engine->closeRecordingPart(rig->makeFile(QStringLiteral("falha.mp4"), 10));
        QTRY_COMPARE_WITH_TIMEOUT(jobs().last().state, UploadJob::State::Failed, NetworkWaitMs);
        QCOMPARE(notices.size(), 2);
        QVERIFY(notices.last().first().toString().contains(QStringLiteral("falha.mp4")));
    }

    void webhookEventsCarryTheUploadedFile()
    {
        QVERIFY(WebhookEvents::isKnown(QStringLiteral("recording.uploaded")));
        QVERIFY(WebhookEvents::isKnown(QStringLiteral("recording.upload_failed")));
        CloudWebhookEvents events(rig->controller.get());
        QSignalSpy occurred(&events, &CloudWebhookEvents::occurred);
        const QString path = rig->makeFile(QStringLiteral("parte.mp4"), 2 * CloudRig::PartSize);
        engine->closeRecordingPart(path);
        QTRY_COMPARE_WITH_TIMEOUT(occurred.size(), 1, NetworkWaitMs);
        QCOMPARE(occurred.first().at(0).toString(), QStringLiteral("recording.uploaded"));
        const QJsonObject data = occurred.first().at(1).toJsonObject();
        QCOMPARE(data.value(QStringLiteral("file")).toString(), QFileInfo(path).absoluteFilePath());
        QCOMPARE(data.value(QStringLiteral("kind")).toString(), QStringLiteral("program"));
        QCOMPARE(data.value(QStringLiteral("provider")).toString(), QStringLiteral("s3"));
        QCOMPARE(data.value(QStringLiteral("preset")).toString(), QStringLiteral("Evento de domingo"));
        QCOMPARE(data.value(QStringLiteral("size_bytes")).toInteger(), 2 * CloudRig::PartSize);
        QCOMPARE(data.value(QStringLiteral("bucket")).toString(), rig->server.bucket);
        QCOMPARE(data.value(QStringLiteral("key")).toString(), jobs().first().location.path);
        QVERIFY(!data.contains(QStringLiteral("link")));
    }

    void driveEventCarriesTheLink()
    {
        UploadJob job = UploadJob::create(QStringLiteral("/g/evento.mp4"), 42, UploadJob::Kind::Replay, CloudSettings::driveId());
        job.location = {CloudSettings::driveId(), QStringLiteral("Gravações"), QStringLiteral("1AbC"),
            QStringLiteral("http://127.0.0.1/arquivo/1AbC")};
        const QJsonObject data = CloudWebhookEvents::uploadedData(job);
        QCOMPARE(data.value(QStringLiteral("kind")).toString(), QStringLiteral("replay"));
        QCOMPARE(data.value(QStringLiteral("folder")).toString(), QStringLiteral("Gravações"));
        QCOMPARE(data.value(QStringLiteral("file_id")).toString(), QStringLiteral("1AbC"));
        QCOMPARE(data.value(QStringLiteral("link")).toString(), QStringLiteral("http://127.0.0.1/arquivo/1AbC"));
        QVERIFY(!data.contains(QStringLiteral("bucket")));
    }

    void webhookIsDeliveredWithTheUploadData()
    {
        LocalHttpServer server;
        FakeWebhookScheduler scheduler;
        WebhookController webhooks({rig->settings.get(), &rig->secrets, inputs, &scheduler,
            rig->dir.filePath(QStringLiteral("deliveries.json")), [] { return QStringLiteral("Evento de domingo"); },
            QStringLiteral("1.4.2")});
        const QString id = webhooks.add({{QStringLiteral("name"), QStringLiteral("Painel da igreja")},
            {QStringLiteral("url"), server.url()},
            {QStringLiteral("events"), QStringList {QStringLiteral("recording.uploaded"), QStringLiteral("recording.upload_failed")}}});
        QVERIFY(!id.isEmpty());
        CloudWebhookEvents events(rig->controller.get());
        connect(&events, &CloudWebhookEvents::occurred, &webhooks, &WebhookController::publish);

        rig->setup->saveS3Secret(QStringLiteral("segredo errado"));
        engine->closeRecordingPart(rig->makeFile(QStringLiteral("parte.mp4"), 10));
        QTRY_COMPARE_WITH_TIMEOUT(server.requests.size(), 1, NetworkWaitMs);
        const QJsonObject body = QJsonDocument::fromJson(server.requests.first().body).object();
        QCOMPARE(body.value(QStringLiteral("event")).toString(), QStringLiteral("recording.upload_failed"));
        const QJsonObject data = body.value(QStringLiteral("data")).toObject();
        QCOMPARE(data.value(QStringLiteral("provider")).toString(), QStringLiteral("s3"));
        QVERIFY(!data.value(QStringLiteral("error")).toString().isEmpty());
        QVERIFY(!server.requests.first().body.contains(rig->server.secret.toUtf8()));
    }

    // --- Lista da tela ---

    void queueModelNotifiesOnlyTheRolesThatChanged()
    {
        UploadQueueModel *model = rig->controller->uploads();
        QSignalSpy inserted(model, &QAbstractItemModel::rowsInserted);
        QSignalSpy changed(model, &QAbstractItemModel::dataChanged);
        setStreaming(true);
        engine->closeRecordingPart(rig->makeFile(QStringLiteral("parte.mp4"), 3 * CloudRig::PartSize));
        QCOMPARE(inserted.size(), 1);
        QCOMPARE(model->count(), 1);
        const QModelIndex row = model->index(0);
        QCOMPARE(row.data(UploadQueueModel::FileNameRole).toString(), QStringLiteral("parte.mp4"));
        QCOMPARE(row.data(UploadQueueModel::StateRole).toString(), QStringLiteral("pending"));
        setStreaming(false);
        waitUploaded(1);
        QVERIFY(!changed.isEmpty());
        for (const QList<QVariant> &signal : std::as_const(changed)) {
            const auto roles = signal.at(2).value<QList<int>>();
            QVERIFY(!roles.isEmpty());
            QVERIFY(!roles.contains(UploadQueueModel::FileNameRole));
            QVERIFY(!roles.contains(UploadQueueModel::JobIdRole));
        }
        QCOMPARE(row.data(UploadQueueModel::StateRole).toString(), QStringLiteral("uploaded"));
        QCOMPARE(row.data(UploadQueueModel::ProgressRole).toDouble(), 1.0);
        QVERIFY(row.data(UploadQueueModel::PlaceRole).toString().startsWith(rig->server.bucket + QLatin1Char('/')));
        rig->controller->remove(row.data(UploadQueueModel::JobIdRole).toString());
        QCOMPARE(model->count(), 0);
    }

    void queueModelShowsOnlyTheFolderOfADriveFile()
    {
        UploadQueue queue {UploadQueueStore {QString()}};
        UploadQueueModel model(&queue);
        UploadJob job = UploadJob::create(QStringLiteral("/gravacoes/a.mp4"), 10, UploadJob::Kind::Program,
                                          CloudSettings::driveId());
        QVERIFY(queue.add(job));
        job.state = UploadJob::State::Uploaded;
        job.location = {QStringLiteral("drive"), QStringLiteral("Gravações"), QStringLiteral("1AbC"),
                        QStringLiteral("https://drive.example/1AbC")};
        queue.update(job);
        QCOMPARE(model.index(0).data(UploadQueueModel::PlaceRole).toString(), QStringLiteral("Gravações"));
        QCOMPARE(model.index(0).data(UploadQueueModel::LinkRole).toString(), QStringLiteral("https://drive.example/1AbC"));
    }

    void queueComesBackAndContinuesAfterReopening()
    {
        setStreaming(true);
        engine->closeRecordingPart(rig->makeFile(QStringLiteral("parte.mp4"), 100));
        delete feed;
        feed = nullptr;
        rig->createController(); // fechou e abriu o 4clip
        QCOMPARE(rig->controller->uploads()->count(), 1);
        createFeed(); // a transmissão continua no ar: espera
        QTest::qWait(100);
        QVERIFY(rig->server.requests.isEmpty());
        setStreaming(false);
        waitUploaded(1);
    }
};

QTEST_GUILESS_MAIN(TestCloudFeed)
#include "tst_cloudfeed.moc"

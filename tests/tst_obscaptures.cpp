#include "ObsEncoders.h"
#include "ObsEngine.h"
#include "ObsProgramEncoders.h"

#include <QFileInfo>
#include <QImage>
#include <QSignalSpy>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QTest>

#include <memory>

#include <obs.h>

using namespace fourclip;

// Integração com a libobs de verdade (só no build com FOURCLIP_WITH_LIBOBS; o teste é um .app com a
// libobs dentro, como o 4clip): MultiCorder grava um arquivo por input e o replay salva os últimos
// segundos. Sem a libobs iniciando nesta máquina, o teste é pulado (não falha).
class TestObsCaptures : public QObject
{
    Q_OBJECT

private:
    static constexpr int RecordMs = 2500;
    static constexpr int StopTimeoutMs = 15000;
    static constexpr qint64 MinimumBytes = 10 * 1024;

    QTemporaryDir dir;
    std::unique_ptr<ObsEngine> engine;
    const OutputEncoding encoding{RecordingTarget::Codec::H264, 4000, 160, AudioMixes::Master};

    Project project() const
    {
        QImage picture(320, 180, QImage::Format_RGB32);
        picture.fill(QColor(30, 90, 200));
        const QString png = dir.filePath(QStringLiteral("azul.png"));
        picture.save(png);

        Input image;
        image.id = 1;
        image.name = QStringLiteral("Imagem");
        image.kind = InputKind::Image;
        image.settings.insert(QStringLiteral("file"), png);
        Project result;
        result.name = QStringLiteral("Teste");
        result.inputs = {image, titleInput()};
        result.program = 1;
        return result;
    }

    static qint64 sizeOf(const QString &path) { return QFileInfo(path).size(); }

    // Encoders de vídeo em uso agora (ISO, gravação, replay).
    static int activeVideoEncoders()
    {
        int count = 0;
        obs_enum_encoders(
            [](void *data, obs_encoder_t *encoder) {
                if (obs_encoder_get_type(encoder) == OBS_ENCODER_VIDEO && obs_encoder_active(encoder))
                    ++*static_cast<int *>(data);
                return true;
            },
            &count);
        return count;
    }

    static Input titleInput()
    {
        Input title;
        title.id = 2;
        title.name = QStringLiteral("Título");
        title.kind = InputKind::Title;
        title.slide = {QStringLiteral("Bem-vindos"), QStringLiteral("Teste do MultiCorder")};
        return title;
    }

private slots:
    void initTestCase()
    {
        QStandardPaths::setTestModeEnabled(true);
        QVERIFY(dir.isValid());
        // FOURCLIP_KEEP_TEST_FILES=1 deixa os arquivos gravados para conferir (ex.: com ffprobe).
        dir.setAutoRemove(!qEnvironmentVariableIsSet("FOURCLIP_KEEP_TEST_FILES"));
        qInfo() << "Arquivos em" << dir.path();
        QString error;
        engine = ObsEngine::create(&error);
        if (!engine)
            QSKIP(qPrintable(QStringLiteral("libobs não iniciou: %1").arg(error)));
        engine->loadProject(project());
        engine->setProgramSource(1);
    }

    void cleanupTestCase() { engine.reset(); }

    void multiCorderWritesOneFilePerInput()
    {
        const QList<IsoTarget> targets{{1, dir.filePath(QStringLiteral("iso-imagem.mp4"))},
                                       {2, dir.filePath(QStringLiteral("iso-titulo.mp4"))}};
        QSignalSpy state(engine.get(), &Engine::isoRecordingStateChanged);
        QSignalSpy failed(engine.get(), &Engine::isoRecordingFailed);
        engine->startIsoRecording(targets, encoding);
        QCOMPARE(state.size(), 1);
        QCOMPARE(state.first().first().toBool(), true);
        QTest::qWait(RecordMs);
        const qint64 midway = sizeOf(targets.at(0).path);

        engine->stopIsoRecording();
        QVERIFY(state.wait(StopTimeoutMs));
        QCOMPARE(state.last().first().toBool(), false);
        QCOMPARE(failed.size(), 0);
        for (const IsoTarget &target : targets) {
            qInfo() << QFileInfo(target.path).fileName() << sizeOf(target.path) << "bytes";
            QVERIFY2(sizeOf(target.path) > MinimumBytes, qPrintable(target.path));
        }
        QVERIFY(sizeOf(targets.at(0).path) >= midway);
    }

    void unknownInputFailsWithoutStoppingTheOthers()
    {
        const QList<IsoTarget> targets{{1, dir.filePath(QStringLiteral("iso-2.mp4"))},
                                       {99, dir.filePath(QStringLiteral("iso-nada.mp4"))}};
        QSignalSpy state(engine.get(), &Engine::isoRecordingStateChanged);
        QSignalSpy failed(engine.get(), &Engine::isoRecordingFailed);
        engine->startIsoRecording(targets, encoding);
        QCOMPARE(failed.size(), 1);
        QCOMPARE(failed.first().first().toInt(), 99);
        QCOMPARE(state.first().first().toBool(), true);
        QTest::qWait(1000);
        engine->stopIsoRecording();
        QVERIFY(state.wait(StopTimeoutMs));
        QVERIFY(!QFileInfo::exists(targets.at(1).path));
    }

    void replaySavesTheLastSeconds()
    {
        QSignalSpy state(engine.get(), &Engine::replayBufferStateChanged);
        QSignalSpy saved(engine.get(), &Engine::replaySaved);
        QSignalSpy failed(engine.get(), &Engine::replayFailed);
        engine->startReplayBuffer(5, encoding);
        QVERIFY(state.wait(StopTimeoutMs));
        QCOMPARE(state.last().first().toBool(), true);
        QTest::qWait(RecordMs);

        const QString path = dir.filePath(QStringLiteral("Teste_Replay_001.mp4"));
        engine->saveReplay(path);
        QVERIFY(saved.wait(StopTimeoutMs));
        QCOMPARE(failed.size(), 0);
        QCOMPARE(QFileInfo(saved.first().first().toString()).canonicalFilePath(), QFileInfo(path).canonicalFilePath());
        qInfo() << QFileInfo(path).fileName() << sizeOf(path) << "bytes";
        QVERIFY(sizeOf(path) > MinimumBytes);

        engine->stopReplayBuffer();
        QVERIFY(state.wait(StopTimeoutMs));
        QCOMPARE(state.last().first().toBool(), false);
    }

    // Abrir um preset com outro formato com o replay ligado: o formato troca e o replay volta.
    void replayDoesNotBlockOpeningAnotherFormat()
    {
        QSignalSpy state(engine.get(), &Engine::replayBufferStateChanged);
        QSignalSpy refused(engine.get(), &Engine::videoFormatChanged);
        engine->startReplayBuffer(5, encoding);
        QVERIFY(state.wait(StopTimeoutMs));
        Project other = project();
        other.format.width = 1280;
        other.format.height = 720;
        engine->loadProject(other);
        QCOMPARE(refused.size(), 0);
        QTRY_VERIFY_WITH_TIMEOUT(state.size() >= 2 && state.last().first().toBool(), StopTimeoutMs);
        QTest::qWait(RecordMs);

        QSignalSpy saved(engine.get(), &Engine::replaySaved);
        const QString path = dir.filePath(QStringLiteral("Teste_Replay_720.mp4"));
        engine->saveReplay(path);
        QVERIFY(saved.wait(StopTimeoutMs));
        QVERIFY(sizeOf(path) > MinimumBytes);
        engine->stopReplayBuffer();
        QTRY_VERIFY_WITH_TIMEOUT(!state.last().first().toBool(), StopTimeoutMs);
    }

    // Apagar um input com ISO fecha o arquivo dele (a cena não fica viva no view) e avisa; os
    // outros continuam.
    void removingARecordedInputClosesItsFile()
    {
        const QList<IsoTarget> targets{{1, dir.filePath(QStringLiteral("apagado-1.mp4"))},
                                       {2, dir.filePath(QStringLiteral("apagado-2.mp4"))}};
        QSignalSpy state(engine.get(), &Engine::isoRecordingStateChanged);
        QSignalSpy failed(engine.get(), &Engine::isoRecordingFailed);
        engine->startIsoRecording(targets, encoding);
        QTest::qWait(RecordMs);
        engine->removeInput(2);
        QCOMPARE(failed.size(), 1);
        QCOMPARE(failed.first().first().toInt(), 2);
        QCOMPARE(state.size(), 1); // o input 1 continua gravando
        const qint64 closed = sizeOf(targets.at(1).path);
        const qint64 other = sizeOf(targets.at(0).path);
        QTest::qWait(RecordMs);
        QCOMPARE(sizeOf(targets.at(1).path), closed);
        QVERIFY(sizeOf(targets.at(0).path) > other);
        QVERIFY(closed > MinimumBytes);

        engine->stopIsoRecording();
        QVERIFY(state.wait(StopTimeoutMs));
        QCOMPARE(state.last().first().toBool(), false);
        engine->addInput(titleInput());
    }

    // Outro preset: as cenas do anterior saem, então os ISOs fecham na hora.
    void openingAnotherPresetClosesTheMultiCorder()
    {
        const QList<IsoTarget> targets{{1, dir.filePath(QStringLiteral("preset-antigo.mp4"))}};
        QSignalSpy state(engine.get(), &Engine::isoRecordingStateChanged);
        engine->startIsoRecording(targets, encoding);
        QTest::qWait(RecordMs);
        Project other = project();
        other.inputs.first().id = 10;
        other.inputs.last().id = 11;
        other.program = 10;
        engine->loadProject(other);
        QCOMPARE(state.size(), 2);
        QCOMPARE(state.last().first().toBool(), false);
        const qint64 closed = sizeOf(targets.first().path);
        QTest::qWait(1000);
        QCOMPARE(sizeOf(targets.first().path), closed);
        QVERIFY(closed > MinimumBytes);
        engine->loadProject(project());
        engine->setProgramSource(1);
    }

    // Um save de cada vez: o segundo antes do aviso do primeiro é recusado (não vira um só arquivo).
    void secondSaveIsRefusedWhileTheFirstIsPending()
    {
        QSignalSpy state(engine.get(), &Engine::replayBufferStateChanged);
        QSignalSpy saved(engine.get(), &Engine::replaySaved);
        QSignalSpy failed(engine.get(), &Engine::replayFailed);
        engine->startReplayBuffer(5, encoding);
        QTRY_VERIFY_WITH_TIMEOUT(!state.isEmpty() && state.last().first().toBool(), StopTimeoutMs);
        QTest::qWait(RecordMs);
        const QString first = dir.filePath(QStringLiteral("dup_001.mp4"));
        const QString second = dir.filePath(QStringLiteral("dup_002.mp4"));
        engine->saveReplay(first);
        engine->saveReplay(second);
        QCOMPARE(failed.size(), 1);
        QVERIFY(saved.wait(StopTimeoutMs));
        QVERIFY(sizeOf(first) > MinimumBytes);
        QVERIFY(!QFileInfo::exists(second));
        engine->saveReplay(second);
        QTRY_COMPARE_WITH_TIMEOUT(saved.size(), 2, StopTimeoutMs);
        QVERIFY(sizeOf(second) > MinimumBytes);
    }

    // Replay e gravação do program com a mesma qualidade codificam uma vez só; o mesmo preset
    // aberto de novo não derruba o replay.
    void replayAndRecordingShareTheProgramEncoder()
    {
        QSignalSpy replayState(engine.get(), &Engine::replayBufferStateChanged);
        QSignalSpy recordState(engine.get(), &Engine::recordingStateChanged);
        RecordingTarget target;
        target.path = dir.filePath(QStringLiteral("program.mp4"));
        target.folder = dir.path();
        target.namePattern = QStringLiteral("program");
        target.extension = QStringLiteral("mp4");
        target.videoKbps = encoding.videoKbps;
        target.audioKbps = encoding.audioKbps;
        engine->setRecordingTarget(target);
        engine->setRecording(true);
        QVERIFY(recordState.wait(StopTimeoutMs));
        QCOMPARE(activeVideoEncoders(), 1);
        QTest::qWait(RecordMs);

        engine->loadProject(project()); // mesmo formato e gravação ligada: o replay fica
        QTest::qWait(500);
        QCOMPARE(replayState.size(), 0);

        engine->setRecording(false);
        QTRY_VERIFY_WITH_TIMEOUT(!recordState.last().first().toBool(), StopTimeoutMs);
        qInfo() << "program.mp4" << sizeOf(target.path) << "bytes";
        QVERIFY(sizeOf(target.path) > MinimumBytes);
        engine->stopReplayBuffer();
        QTRY_VERIFY_WITH_TIMEOUT(!replayState.isEmpty() && !replayState.last().first().toBool(), StopTimeoutMs);
    }

    // A libobs fixa a mixagem na criação do encoder: o AAC lê o bus pedido; inválido vira o Master.
    void audioEncoderReadsTheChosenMix()
    {
        const OBSEncoderAutoRelease bus = ObsEncoders::createAudio(160, 2, "Teste · bus B", nullptr);
        QVERIFY(bus);
        QCOMPARE(int(obs_encoder_get_mixer_index(bus)), 2);
        const OBSEncoderAutoRelease invalid = ObsEncoders::createAudio(160, 9, "Teste · inválido", nullptr);
        QVERIFY(invalid);
        QCOMPARE(int(obs_encoder_get_mixer_index(invalid)), AudioMixes::Master);
    }

    // O AAC do program é dividido só por quem pede a mesma taxa e a mesma mixagem.
    void programEncodersShareOnlyTheSameMix()
    {
        ObsProgramEncoders encoders;
        const OBSEncoder master = encoders.audio(160, AudioMixes::Master);
        QVERIFY(master);
        QCOMPARE(encoders.audio(160, AudioMixes::Master).Get(), master.Get());
        const OBSEncoder bus = encoders.audio(160, 2);
        QVERIFY(bus);
        QVERIFY(bus.Get() != master.Get());
        QCOMPARE(int(obs_encoder_get_mixer_index(bus)), 2);
        const OBSEncoder again = encoders.audio(160, AudioMixes::Master);
        QCOMPARE(int(obs_encoder_get_mixer_index(again)), AudioMixes::Master);

        // A mixagem não muda o vídeo: gravação num bus e replay no Master dividem o encoder.
        OutputEncoding onBus = encoding;
        onBus.audioMix = 2;
        const OBSEncoder video = encoders.video(encoding);
        QVERIFY(video);
        QCOMPARE(encoders.video(onBus).Get(), video.Get());
    }

    // Gravação com o som de um bus: a saída sobe e o arquivo cresce como no Master.
    void recordingOnBusWritesFile()
    {
        QSignalSpy recordState(engine.get(), &Engine::recordingStateChanged);
        RecordingTarget target;
        target.path = dir.filePath(QStringLiteral("bus-a.mp4"));
        target.folder = dir.path();
        target.namePattern = QStringLiteral("bus-a");
        target.extension = QStringLiteral("mp4");
        target.videoKbps = encoding.videoKbps;
        target.audioKbps = encoding.audioKbps;
        target.audioMix = 1;
        engine->setRecordingTarget(target);
        engine->setRecording(true);
        QVERIFY(recordState.wait(StopTimeoutMs));
        QVERIFY(recordState.last().first().toBool());
        QTest::qWait(RecordMs);
        engine->setRecording(false);
        QTRY_VERIFY_WITH_TIMEOUT(!recordState.last().first().toBool(), StopTimeoutMs);
        qInfo() << "bus-a.mp4" << sizeOf(target.path) << "bytes";
        QVERIFY(sizeOf(target.path) > MinimumBytes);
    }
};

QTEST_MAIN(TestObsCaptures)
#include "tst_obscaptures.moc"

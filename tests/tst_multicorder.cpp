#include "FakeEngine.h"
#include "InputModel.h"
#include "MemorySecretStore.h"
#include "MultiCorderController.h"
#include "OnAirWatch.h"
#include "OutputController.h"
#include "ProjectSerializer.h"
#include "RecordingController.h"
#include "ReplayController.h"
#include "StreamingController.h"

#include <QDir>
#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>

using namespace fourclip;
using fourclip::test::FakeEngine;

// MultiCorder (ISO): configurações no preset, nomes dos arquivos, estimativas de disco e as
// regras do controlador (ligar, junto com REC, inputs marcados).
class TestMultiCorder : public QObject
{
    Q_OBJECT

private:
    const QDateTime when{QDate(2026, 11, 16), QTime(18, 2, 35)};
    QTemporaryDir dir;
    FakeEngine *engine = nullptr;
    InputModel *inputs = nullptr;
    MemorySecretStore secrets;
    StreamingController *streaming = nullptr;
    RecordingController *recording = nullptr;
    OutputController *output = nullptr;
    MultiCorderController *multiCorder = nullptr;

    static Input input(InputId id, const QString &name, InputKind::Value kind, const QString &file = {})
    {
        Input result;
        result.id = id;
        result.name = name;
        result.kind = kind;
        result.detail = InputKind::displayName(kind);
        if (!file.isEmpty())
            result.settings.insert(QStringLiteral("file"), file);
        return result;
    }

    static QList<Input> someInputs()
    {
        return {input(1, QStringLiteral("Câmera Púlpito"), InputKind::Camera),
                input(2, QStringLiteral("Câmera 1/2: Geral"), InputKind::Camera),
                input(3, QStringLiteral("Mesa de som"), InputKind::Video, QStringLiteral("/m/som.wav")),
                input(4, QStringLiteral("Slides"), InputKind::Slides, QStringLiteral("/m/slides.pdf"))};
    }

    void mark(std::initializer_list<InputId> ids)
    {
        for (InputId id : ids)
            multiCorder->setMarked(id, true);
    }

private slots:
    void init()
    {
        engine = new FakeEngine(this);
        inputs = new InputModel(this);
        inputs->setInputs(someInputs());
        streaming = new StreamingController(&secrets, keepChosenMix, this);
        recording = new RecordingController([] { return QStringLiteral("Evento"); }, [this] { return when; },
                                            keepChosenMix, this);
        recording->update({{QStringLiteral("folder"), dir.path()}});
        output = new OutputController(engine, streaming, recording, this);
        multiCorder = new MultiCorderController({engine, inputs, recording, output}, this);
    }

    void cleanup()
    {
        delete multiCorder;
        delete output;
        delete recording;
        delete streaming;
        delete inputs;
        delete engine;
        for (const QString &file : QDir(dir.path()).entryList(QDir::Files))
            QFile::remove(dir.filePath(file));
    }

    // --- Domínio e preset ---

    void oldPresetWithoutTheFieldsUsesTheDefaults()
    {
        const RecordingSettings settings = RecordingSettings::fromMap({{QStringLiteral("quality"), QStringLiteral("hevc")}});
        QVERIFY(settings.multiCorder.isoInputs.isEmpty());
        QCOMPARE(settings.multiCorder.isoQuality, MultiCorderSettings::IsoQuality::SameAsProgram);
        QVERIFY(settings.multiCorder.isoWithRecording);
        QVERIFY(!settings.multiCorder.replayEnabled);
        QCOMPARE(settings.multiCorder.replaySeconds, 30);
    }

    void settingsRoundTripAndClampReplaySeconds_data()
    {
        QTest::addColumn<int>("stored");
        QTest::addColumn<int>("expected");
        QTest::newRow("dentro") << 45 << 45;
        QTest::newRow("curto demais") << 3 << 10;
        QTest::newRow("longo demais") << 600 << 120;
    }

    void settingsRoundTripAndClampReplaySeconds()
    {
        QFETCH(int, stored);
        QFETCH(int, expected);
        RecordingSettings settings;
        settings.multiCorder.isoInputs = {4, 1};
        settings.multiCorder.isoQuality = MultiCorderSettings::IsoQuality::ProResProxy;
        settings.multiCorder.isoWithRecording = false;
        settings.multiCorder.replayEnabled = true;
        QVariantMap map = settings.toMap();
        map.insert(QStringLiteral("replaySeconds"), stored);
        const RecordingSettings read = RecordingSettings::fromMap(map);
        QCOMPARE(read.multiCorder.isoInputs, (QList<InputId>{4, 1}));
        QCOMPARE(read.multiCorder.isoQuality, MultiCorderSettings::IsoQuality::ProResProxy);
        QVERIFY(!read.multiCorder.isoWithRecording);
        QVERIFY(read.multiCorder.replayEnabled);
        QCOMPARE(read.multiCorder.replaySeconds, expected);
    }

    void repeatedIdsAreReadOnce()
    {
        const MultiCorderSettings read = MultiCorderSettings::fromMap(
            {{QStringLiteral("isoInputs"), QVariantList{2, 2, 1, QStringLiteral("x")}}});
        QCOMPARE(read.isoInputs, (QList<InputId>{2, 1}));
    }

    void openingAPresetDropsInputsThatDoNotExist()
    {
        Project project;
        project.name = QStringLiteral("P");
        project.inputs = someInputs();
        project.recording.multiCorder.isoInputs = {1, 99, 4};
        Project read;
        QString error;
        QVERIFY(ProjectSerializer::fromJson(ProjectSerializer::toJson(project), &read, &error, nullptr));
        QCOMPARE(read.recording.multiCorder.isoInputs, (QList<InputId>{1, 4}));
    }

    // Um Vídeo/áudio com arquivo de som grava WAV; todo o resto grava a imagem.
    void audioFileMakesTheInputAudioOnly()
    {
        const QList<Input> list = someInputs();
        QCOMPARE(MultiCorderSettings::contentOf(list.at(0)), IsoContent::Picture);
        QCOMPARE(MultiCorderSettings::contentOf(list.at(2)), IsoContent::AudioOnly);
        QCOMPARE(MultiCorderSettings::contentOf(list.at(3)), IsoContent::Picture);
        const auto video = [](const QString &file) { return input(5, QStringLiteral("Vídeo"), InputKind::Video, file); };
        QCOMPARE(MultiCorderSettings::contentOf(video(QStringLiteral("/a.mp3"))), IsoContent::AudioOnly);
        QCOMPARE(MultiCorderSettings::contentOf(video(QStringLiteral("/a.mp4"))), IsoContent::Picture);
        QCOMPARE(MultiCorderSettings::contentOf(video({})), IsoContent::Picture);
        QCOMPARE(MultiCorderSettings::audioOnlyIds(list), (QSet<InputId>{3}));
        QCOMPARE(MultiCorderSettings::pictureCount({1, 3, 4}, list), 2);
    }

    // Marca de input só de áudio continua ao abrir o preset (grava WAV); só os inexistentes saem.
    void openingAPresetKeepsAudioOnlyMarks()
    {
        Project project;
        project.name = QStringLiteral("P");
        project.inputs = someInputs();
        project.recording.multiCorder.isoInputs = {1, 3, 99};
        Project read;
        QString error;
        QVERIFY(ProjectSerializer::fromJson(ProjectSerializer::toJson(project), &read, &error, nullptr));
        QCOMPARE(read.recording.multiCorder.isoInputs, (QList<InputId>{1, 3}));
    }

    // --- Nomes ---

    void isoFileNameGetsTheCleanInputName()
    {
        RecordingSettings settings;
        const auto naming = RecordingSettings::FileNaming::iso(QStringLiteral("Evento"), QStringLiteral("Câmera 1/2: Geral"));
        QCOMPARE(settings.fileName(naming, when), QStringLiteral("Evento_2026-11-16_18-02-35_Câmera 1 2 Geral.mp4"));
        settings.namePattern = QStringLiteral("{input} - {preset}");
        QCOMPARE(settings.fileName(naming, when), QStringLiteral("Câmera 1 2 Geral - Evento.mp4"));
    }

    // O WAV tem o mesmo nome do ISO, com a extensão própria (a qualidade do ISO não muda).
    void audioIsoFileNameEndsInWav()
    {
        RecordingSettings settings;
        const auto naming = RecordingSettings::FileNaming::isoAudio(QStringLiteral("Evento"), QStringLiteral("Mesa de som"));
        QCOMPARE(settings.fileName(naming, when), QStringLiteral("Evento_2026-11-16_18-02-35_Mesa de som.wav"));
        settings.multiCorder.isoQuality = MultiCorderSettings::IsoQuality::ProResProxy;
        settings.container = RecordingSettings::Container::Mov;
        QCOMPARE(settings.fileName(naming, when), QStringLiteral("Evento_2026-11-16_18-02-35_Mesa de som.wav"));
    }

    void programFileNameUsesProgramAndCounter()
    {
        RecordingSettings settings;
        settings.namePattern = QStringLiteral("{preset}_{input}_{contador}");
        QCOMPARE(settings.fileName(QStringLiteral("Evento"), when), QStringLiteral("Evento_Program_001.mp4"));
    }

    void replayNameAlwaysHasACounter()
    {
        RecordingSettings settings;
        QCOMPARE(settings.fileName(RecordingSettings::FileNaming::replay(QStringLiteral("Evento")), when),
                 QStringLiteral("Evento_2026-11-16_18-02-35_001.mp4"));
        settings.namePattern = QStringLiteral("{preset}_{input}");
        QCOMPARE(settings.fileName(RecordingSettings::FileNaming::replay(QStringLiteral("Evento")), when),
                 QStringLiteral("Evento_Replay_001.mp4"));
    }

    void counterSkipsFilesThatExist()
    {
        recording->update({{QStringLiteral("namePattern"), QStringLiteral("{preset}_{input}_{contador}")}});
        QFile taken(dir.filePath(QStringLiteral("Evento_Program_001.mp4")));
        QVERIFY(taken.open(QIODevice::WriteOnly));
        taken.close();
        QString error;
        const QString path = recording->filePath(RecordingSettings::FileNaming::program(QStringLiteral("Evento")), &error);
        QCOMPARE(QFileInfo(path).fileName(), QStringLiteral("Evento_Program_002.mp4"));
    }

    // --- Estimativas ---

    void estimatesFollowQualityAndMarkedInputs()
    {
        RecordingSettings settings; // H.264 12 Mbps + AAC 160 kbps ≈ 5,47 GB/h
        settings.multiCorder.isoInputs = {1, 2};
        QCOMPARE(settings.isoGigabytesPerInput(), settings.gigabytesPerHour());
        QCOMPARE(settings.isoGigabytesPerHour({}), 2 * settings.gigabytesPerHour());
        QCOMPARE(settings.totalGigabytesPerHour({}), 3 * settings.gigabytesPerHour());
        settings.multiCorder.isoQuality = MultiCorderSettings::IsoQuality::ProResProxy;
        QVERIFY(qAbs(settings.isoGigabytesPerInput() - 20.32) < 0.01);
        QCOMPARE(settings.isoExtension(), QStringLiteral("mov"));
    }

    // WAV 24 bits estéreo a 48 kHz: 2304 kbps ≈ 1,04 GB/h, com qualquer qualidade do ISO.
    void estimatesCountWavForAudioOnlyInputs()
    {
        RecordingSettings settings;
        settings.multiCorder.isoInputs = {1, 3};
        const QSet<InputId> audioOnly{3};
        QVERIFY(qAbs(RecordingSettings::wavGigabytesPerHour() - 1.0368) < 0.0001);
        QCOMPARE(settings.isoGigabytesPerHour(audioOnly),
                 settings.isoGigabytesPerInput() + RecordingSettings::wavGigabytesPerHour());
        settings.multiCorder.isoQuality = MultiCorderSettings::IsoQuality::ProResProxy;
        QCOMPARE(settings.isoGigabytesPerHour(audioOnly),
                 settings.isoGigabytesPerInput() + RecordingSettings::wavGigabytesPerHour());
        QCOMPARE(settings.totalGigabytesPerHour(audioOnly),
                 settings.gigabytesPerHour() + settings.isoGigabytesPerHour(audioOnly));
    }

    void replayMemoryComesFromTheProgramBitrate()
    {
        RecordingSettings settings;
        settings.multiCorder.replaySeconds = 30; // (12000 + 160) kbps × 30 s / 8 ≈ 46 MB
        QCOMPARE(settings.replayMegabytes(), 46);
        settings.quality = RecordingSettings::Quality::Economy;
        QCOMPARE(settings.replayMegabytes(), 23);
    }

    void diskLevelsFollowTheMockup_data()
    {
        QTest::addColumn<double>("hours");
        QTest::addColumn<QString>("level");
        QTest::newRow("pouco") << 3.9 << QStringLiteral("low");
        QTest::newRow("alguns eventos") << 4.0 << QStringLiteral("some");
        QTest::newRow("quase") << 11.9 << QStringLiteral("some");
        QTest::newRow("sobra") << 12.0 << QStringLiteral("plenty");
    }

    void diskLevelsFollowTheMockup()
    {
        QFETCH(double, hours);
        QFETCH(QString, level);
        QCOMPARE(RecordingController::diskLevel(hours), level);
    }

    void diskHoursCountTheMultiCorder()
    {
        const double programOnly = recording->disk().value(QStringLiteral("hours")).toDouble();
        mark({1, 2});
        const double withIso = recording->disk().value(QStringLiteral("hours")).toDouble();
        QVERIFY(qAbs(withIso * 3 - programOnly) < programOnly * 0.01);
    }

    // O disco conta o WAV do input só de áudio, não a taxa do vídeo.
    void diskHoursCountTheWavRate()
    {
        const double free = recording->disk().value(QStringLiteral("freeGigabytes")).toDouble();
        mark({1, 3});
        const double hours = recording->disk().value(QStringLiteral("hours")).toDouble();
        const RecordingSettings &settings = recording->settings();
        const double rate = 2 * settings.gigabytesPerHour() + RecordingSettings::wavGigabytesPerHour();
        QCOMPARE(recording->totalGigabytesPerHour(), rate);
        QVERIFY(qAbs(hours - free / rate) < (free / rate) * 0.01);
    }

    // --- Controlador ---

    void listShowsAudioOnlyInputsToo()
    {
        const QVariantList list = multiCorder->inputs();
        QCOMPARE(list.size(), 4);
        QCOMPARE(list.at(0).toMap().value(QStringLiteral("name")).toString(), QStringLiteral("Câmera Púlpito"));
        QCOMPARE(list.at(3).toMap().value(QStringLiteral("number")).toInt(), 4);
        for (int row = 0; row < list.size(); ++row)
            QCOMPARE(list.at(row).toMap().value(QStringLiteral("audioOnly")).toBool(), row == 2);
    }

    void markingIgnoresUnknownInputs()
    {
        QSignalSpy changed(multiCorder, &MultiCorderController::inputsChanged);
        multiCorder->setMarked(99, true);
        QCOMPARE(multiCorder->markedCount(), 0);
        QCOMPARE(changed.size(), 0);
        mark({4, 1, 3});
        QCOMPARE(recording->settings().multiCorder.isoInputs, (QList<InputId>{4, 1, 3}));
        QVERIFY(multiCorder->inputs().at(0).toMap().value(QStringLiteral("marked")).toBool());
        QVERIFY(multiCorder->inputs().at(2).toMap().value(QStringLiteral("marked")).toBool());
        multiCorder->setMarked(4, false);
        QCOMPARE(recording->settings().multiCorder.isoInputs, (QList<InputId>{1, 3}));
    }

    // O input só de áudio vai ao motor como WAV, com o nome do input.
    void audioOnlyInputStartsAWavTarget()
    {
        mark({1, 3});
        multiCorder->start();
        QCOMPARE(engine->isoStarts.size(), 1);
        const QList<IsoTarget> files = engine->isoStarts.first().first;
        QCOMPARE(files.size(), 2);
        QCOMPARE(files.at(0).content, IsoContent::Picture);
        QVERIFY(files.at(0).path.endsWith(QStringLiteral(".mp4")));
        QCOMPARE(files.at(1).input, 3);
        QCOMPARE(files.at(1).content, IsoContent::AudioOnly);
        QCOMPARE(QFileInfo(files.at(1).path).fileName(), QStringLiteral("Evento_2026-11-16_18-02-35_Mesa de som.wav"));
    }

    // O WAV entra nos arquivos avisados ao parar (envio para a nuvem, lista de gravações).
    void recordedListsTheWavFile()
    {
        mark({1, 3});
        QSignalSpy recorded(multiCorder, &MultiCorderController::recorded);
        multiCorder->start();
        multiCorder->stop();
        QCOMPARE(recorded.size(), 1);
        const QStringList paths = recorded.first().first().toStringList();
        QCOMPARE(paths.size(), 2);
        QVERIFY(paths.at(1).endsWith(QStringLiteral("Mesa de som.wav")));
    }

    void startWithoutMarkedInputsIsRefused()
    {
        QSignalSpy failed(multiCorder, &MultiCorderController::failed);
        multiCorder->start();
        QCOMPARE(failed.size(), 1);
        QVERIFY(engine->isoStarts.isEmpty());
        QVERIFY(!multiCorder->active());
    }

    void startsOneFilePerMarkedInput()
    {
        mark({1, 2});
        QSignalSpy active(multiCorder, &MultiCorderController::activeChanged);
        multiCorder->start();
        QCOMPARE(engine->isoStarts.size(), 1);
        const QList<IsoTarget> files = engine->isoStarts.first().first;
        QCOMPARE(files.size(), 2);
        QCOMPARE(files.at(0).input, 1);
        QCOMPARE(QFileInfo(files.at(0).path).fileName(), QStringLiteral("Evento_2026-11-16_18-02-35_Câmera Púlpito.mp4"));
        QCOMPARE(QFileInfo(files.at(1).path).fileName(), QStringLiteral("Evento_2026-11-16_18-02-35_Câmera 1 2 Geral.mp4"));
        QCOMPARE(QFileInfo(files.at(0).path).absolutePath(), QFileInfo(dir.path()).absoluteFilePath());
        QVERIFY(multiCorder->active());
        QCOMPARE(active.size(), 1);
        QCOMPARE(multiCorder->time(), QStringLiteral("00:00:00"));

        multiCorder->toggle();
        QCOMPARE(engine->isoStops, 1);
        QVERIFY(!multiCorder->active());
    }

    // Os ISOs gravam o som da mixagem escolhida para a gravação.
    void isoUsesRecordingMix()
    {
        recording->update({{QStringLiteral("audioMix"), 3}});
        mark({1});
        multiCorder->start();
        QCOMPARE(engine->isoStarts.size(), 1);
        QCOMPARE(engine->isoStarts.last().second.audioMix, 3);
    }

    void qualityChoosesTheEncoding()
    {
        mark({1});
        recording->update({{QStringLiteral("isoQuality"), QStringLiteral("proresProxy")}});
        multiCorder->start();
        const OutputEncoding encoding = engine->isoStarts.first().second;
        QCOMPARE(encoding.codec, RecordingTarget::Codec::ProRes);
        QCOMPARE(encoding.videoKbps, 45000);
        QVERIFY(engine->isoStarts.first().first.first().path.endsWith(QStringLiteral(".mov")));
    }

    void sameAsProgramFollowsTheRecordingQuality()
    {
        mark({1});
        recording->update({{QStringLiteral("quality"), QStringLiteral("hevc")}});
        multiCorder->start();
        const OutputEncoding encoding = engine->isoStarts.first().second;
        QCOMPARE(encoding.codec, RecordingTarget::Codec::Hevc);
        QCOMPARE(encoding.videoKbps, 8000);
    }

    void recordStartsAndStopsTheMultiCorderTogether()
    {
        mark({1});
        output->toggleRecording();
        QVERIFY(output->recording());
        QVERIFY(multiCorder->active());
        output->toggleRecording();
        QVERIFY(!multiCorder->active());
        QCOMPARE(engine->isoStops, 1);
    }

    void recordWithoutMarkedInputsRecordsOnlyTheProgram()
    {
        QSignalSpy failed(multiCorder, &MultiCorderController::failed);
        output->toggleRecording();
        QVERIFY(output->recording());
        QVERIFY(engine->isoStarts.isEmpty());
        QCOMPARE(failed.size(), 0);
    }

    void optionOffKeepsRecordAlone()
    {
        mark({1});
        recording->update({{QStringLiteral("isoWithRecording"), false}});
        output->toggleRecording();
        QVERIFY(engine->isoStarts.isEmpty());
    }

    void multiCorderStartedByHandSurvivesStopRecording()
    {
        mark({1});
        recording->update({{QStringLiteral("isoWithRecording"), false}});
        multiCorder->start();
        output->toggleRecording();
        output->toggleRecording();
        QVERIFY(multiCorder->active());
        QCOMPARE(engine->isoStops, 0);
    }

    void removedInputLeavesTheList()
    {
        mark({1, 2});
        inputs->remove(1);
        QCOMPARE(recording->settings().multiCorder.isoInputs, (QList<InputId>{2}));
        QCOMPARE(multiCorder->markedCount(), 1);
    }

    void engineFailureNamesTheInput()
    {
        QSignalSpy failed(multiCorder, &MultiCorderController::failed);
        emit engine->isoRecordingFailed(2, QStringLiteral("disco cheio"));
        QCOMPARE(failed.size(), 1);
        QVERIFY(failed.first().first().toString().contains(QStringLiteral("Câmera 1/2: Geral")));
    }

    void engineThatRefusesKeepsItOff()
    {
        mark({1});
        engine->acceptOutputs = false;
        multiCorder->start();
        QVERIFY(!multiCorder->active());
    }

    // --- No ar ---

    // O MultiCorder conta como no ar; o replay não trava nada (o motor troca o formato
    // parando e religando o replay).
    void multiCorderCountsAsOnAirAndReplayLocksNothing()
    {
        ReplayController replay(engine, recording);
        OnAirWatch watch(output, nullptr);
        watch.watchMultiCorder(multiCorder);
        QSignalSpy onAir(&watch, &OnAirWatch::onAirChanged);
        QSignalSpy locked(&watch, &OnAirWatch::videoLockedChanged);

        recording->update({{QStringLiteral("replayEnabled"), true}});
        QVERIFY(replay.active());
        QVERIFY(!watch.onAir());
        QVERIFY(!watch.videoLocked());
        QCOMPARE(locked.size(), 0);

        mark({1});
        multiCorder->start();
        QVERIFY(watch.onAir());
        QVERIFY(watch.videoLocked());
        QCOMPARE(onAir.size(), 1);
        QCOMPARE(locked.size(), 1);
    }
};

QTEST_MAIN(TestMultiCorder)
#include "tst_multicorder.moc"

#include "AudioSettingsController.h"
#include "ExternalOutputController.h"
#include "FakeEngine.h"
#include "InputModel.h"
#include "MemorySecretStore.h"
#include "OnAirWatch.h"
#include "OutputController.h"
#include "ProjectSerializer.h"
#include "RecordingController.h"
#include "ScreenList.h"
#include "StreamingController.h"
#include "VideoSettingsController.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>

using namespace take;
using take::test::FakeEngine;

namespace {

// Um monitor só: as saídas externas existem, mas nenhuma está ligada.
class OneScreen final : public ScreenList
{
public:
    QList<ScreenInfo> screens() const override
    {
        return {{QStringLiteral("Built-in"), QStringLiteral("Tela do MacBook"), 3024, 1964, 120, true}};
    }
};

Input camera(InputId id)
{
    Input input;
    input.id = id;
    input.name = QStringLiteral("Câmera %1").arg(id);
    return input;
}

// Um preset gravado como JSON, com o bloco de áudio trocado (ou sem ele).
Project loadWithAudio(const QJsonValue &audioSettings)
{
    Project project;
    project.name = QStringLiteral("Evento");
    QJsonObject root = QJsonDocument::fromJson(ProjectSerializer::toJson(project)).object();
    root.remove(QStringLiteral("audioSettings"));
    if (!audioSettings.isUndefined())
        root.insert(QStringLiteral("audioSettings"), audioSettings);

    Project loaded;
    QString error;
    const bool ok = ProjectSerializer::fromJson(QJsonDocument(root).toJson(), &loaded, &error, nullptr);
    if (!ok)
        qWarning() << "preset não abriu:" << error;
    return loaded;
}

} // namespace

// Configurações › Áudio e › Vídeo e saída.
class TestAudioVideoSettings : public QObject
{
    Q_OBJECT

private:
    FakeEngine *engine = nullptr;
    MemorySecretStore secrets;
    StreamingController *streaming = nullptr;
    RecordingController *recording = nullptr;
    QTemporaryDir recordingDir;
    OutputController *output = nullptr;
    OneScreen screens;
    InputModel *inputs = nullptr;
    ExternalOutputController *externals = nullptr;
    AudioSettingsController *audio = nullptr;
    OnAirWatch *onAir = nullptr;
    VideoSettingsController *video = nullptr;

private slots:
    void init()
    {
        engine = new FakeEngine(this);
        streaming = new StreamingController(&secrets, this);
        recording = new RecordingController([] { return QStringLiteral("Evento"); }, {}, this);
        recording->update({{QStringLiteral("folder"), recordingDir.path()}});
        output = new OutputController(engine, streaming, recording, this);
        audio = new AudioSettingsController(engine, this);
        inputs = new InputModel(this);
        inputs->setInputs({camera(1), camera(2)});
        externals = new ExternalOutputController(engine, &screens, inputs, this);
        onAir = new OnAirWatch(output, externals, this);
        video = new VideoSettingsController({engine, inputs, onAir}, this);
    }

    void cleanup()
    {
        delete video;
        delete onAir;
        delete externals;
        delete inputs;
        delete audio;
        delete output;
        delete recording;
        delete streaming;
        delete engine;
    }

    // --- Áudio ---

    void audioUpdateGoesToEngine()
    {
        QSignalSpy changed(audio, &AudioSettingsController::changed);
        audio->update({{QStringLiteral("syncOffsetMs"), 120}, {QStringLiteral("mono"), true}});

        QCOMPARE(changed.count(), 1);
        QCOMPARE(engine->audioSettingsCalls.size(), 1);
        QCOMPARE(engine->audioSettingsCalls.last().syncOffsetMs, 120);
        QVERIFY(engine->audioSettingsCalls.last().mono);
        QCOMPARE(audio->settingsMap().value(QStringLiteral("syncOffsetMs")).toInt(), 120);
    }

    void audioSameValueDoesNothing()
    {
        QSignalSpy changed(audio, &AudioSettingsController::changed);
        audio->update({{QStringLiteral("referenceDb"), AudioSettings::DefaultReferenceDb}});
        QCOMPARE(changed.count(), 0);
        QVERIFY(engine->audioSettingsCalls.isEmpty());
    }

    void audioOutOfRangeIsClamped()
    {
        audio->update({{QStringLiteral("syncOffsetMs"), 9000}, {QStringLiteral("referenceDb"), -60}});
        QCOMPARE(audio->settings().syncOffsetMs, AudioSettings::MaxSyncOffsetMs);
        QCOMPARE(audio->referenceDb(), AudioSettings::MinReferenceDb);
    }

    void audioMonitorDeviceMustExist()
    {
        audio->update({{QStringLiteral("monitorDevice"), QStringLiteral("nao-existe")}});
        QVERIFY(audio->settings().monitorDevice.isEmpty());
        QVERIFY(engine->audioSettingsCalls.isEmpty());

        QSignalSpy devices(audio, &AudioSettingsController::devicesChanged);
        audio->update({{QStringLiteral("monitorDevice"), QStringLiteral("usb-1-2")}});
        QCOMPARE(audio->settings().monitorDevice, QStringLiteral("usb-1-2"));
        QCOMPARE(devices.count(), 1);

        audio->update({{QStringLiteral("monitorDevice"), QString()}});
        QVERIFY(audio->settings().monitorDevice.isEmpty());
    }

    void audioMissingDeviceStaysListed()
    {
        AudioSettings saved;
        saved.monitorDevice = QStringLiteral("interface-de-outro-computador");
        audio->reset(saved);

        const QVariantList devices = audio->outputDevices();
        QCOMPARE(devices.size(), 2);
        QVERIFY(devices.last().toMap().value(QStringLiteral("missing")).toBool());
        QVERIFY(engine->audioSettingsCalls.isEmpty()); // loadProject é quem aplica
    }

    void audioRestoreDefaults()
    {
        audio->update({{QStringLiteral("mono"), true}, {QStringLiteral("referenceDb"), -14}});
        audio->restoreDefaults();
        QCOMPARE(audio->settings(), AudioSettings{});
        QCOMPARE(engine->audioSettingsCalls.last(), AudioSettings{});
    }

    void audioSettingsRoundTripInPreset()
    {
        Project project;
        project.name = QStringLiteral("Evento");
        project.audio.monitorDevice = QStringLiteral("usb-1-2");
        project.audio.syncOffsetMs = 80;
        project.audio.mono = true;
        project.audio.referenceDb = -20;

        Project loaded;
        QString error;
        QVERIFY(ProjectSerializer::fromJson(ProjectSerializer::toJson(project), &loaded, &error, nullptr));
        QCOMPARE(loaded.audio, project.audio);
    }

    // Preset de antes da tela de Áudio: sem o bloco, valem os padrões.
    void audioMissingInOldPresetUsesDefaults()
    {
        const Project loaded = loadWithAudio(QJsonValue::Undefined);
        QCOMPARE(loaded.audio, AudioSettings{});
        QCOMPARE(loaded.audio.referenceDb, AudioSettings::DefaultReferenceDb);
        QCOMPARE(loaded.audio.syncOffsetMs, 0);
        QVERIFY(!loaded.audio.mono);
    }

    // Arquivo editado à mão ou de outra versão: valores fora da faixa ficam no limite.
    void audioOutOfRangeInPresetIsClamped()
    {
        const Project high = loadWithAudio(QJsonObject{{QStringLiteral("syncOffsetMs"), 9999},
                                                       {QStringLiteral("referenceDb"), 0}});
        QCOMPARE(high.audio.syncOffsetMs, AudioSettings::MaxSyncOffsetMs);
        QCOMPARE(high.audio.referenceDb, AudioSettings::MaxReferenceDb);

        const Project low = loadWithAudio(QJsonObject{{QStringLiteral("syncOffsetMs"), -40},
                                                      {QStringLiteral("referenceDb"), -99}});
        QCOMPARE(low.audio.syncOffsetMs, AudioSettings::MinSyncOffsetMs);
        QCOMPARE(low.audio.referenceDb, AudioSettings::MinReferenceDb);
    }

    // Tipo errado (texto, lista): não pode sair da faixa nem derrubar a abertura.
    void audioWrongTypesInPresetStayInRange()
    {
        const Project loaded = loadWithAudio(QJsonObject{{QStringLiteral("syncOffsetMs"), QStringLiteral("muito")},
                                                         {QStringLiteral("referenceDb"), QJsonArray{}},
                                                         {QStringLiteral("monitorDevice"), 42}});
        QVERIFY(loaded.audio.syncOffsetMs >= AudioSettings::MinSyncOffsetMs);
        QVERIFY(loaded.audio.syncOffsetMs <= AudioSettings::MaxSyncOffsetMs);
        QVERIFY(loaded.audio.referenceDb >= AudioSettings::MinReferenceDb);
        QVERIFY(loaded.audio.referenceDb <= AudioSettings::MaxReferenceDb);
    }

    // --- Limiter no Master ---

    void limiterUpdateGoesToEngine()
    {
        QSignalSpy changed(audio, &AudioSettingsController::changed);
        audio->update({{QStringLiteral("limiter"), true}});
        QCOMPARE(changed.count(), 1);
        QCOMPARE(engine->audioSettingsCalls.size(), 1);
        QVERIFY(engine->audioSettingsCalls.last().limiter);
        QCOMPARE(engine->audioSettingsCalls.last().limiterCeilingDb, AudioSettings::DefaultLimiterCeilingDb);
        QVERIFY(audio->settingsMap().value(QStringLiteral("limiter")).toBool());

        audio->update({{QStringLiteral("limiterCeilingDb"), -3.5}});
        QCOMPARE(engine->audioSettingsCalls.size(), 2);
        QCOMPARE(engine->audioSettingsCalls.last().limiterCeilingDb, -3.5);
        QCOMPARE(audio->settingsMap().value(QStringLiteral("limiterCeilingDb")).toDouble(), -3.5);
    }

    void limiterSameValueDoesNothing()
    {
        QSignalSpy changed(audio, &AudioSettingsController::changed);
        audio->update({{QStringLiteral("limiter"), false},
                       {QStringLiteral("limiterCeilingDb"), AudioSettings::DefaultLimiterCeilingDb}});
        QCOMPARE(changed.count(), 0);
        QVERIFY(engine->audioSettingsCalls.isEmpty());
    }

    // Fora da faixa fica no limite; fora do passo de 0,5 vai ao passo mais próximo.
    void limiterCeilingClampedAndSnapped()
    {
        audio->update({{QStringLiteral("limiterCeilingDb"), -9.0}});
        QCOMPARE(audio->settings().limiterCeilingDb, AudioSettings::MinLimiterCeilingDb);
        audio->update({{QStringLiteral("limiterCeilingDb"), 2.0}});
        QCOMPARE(audio->settings().limiterCeilingDb, AudioSettings::MaxLimiterCeilingDb);
        audio->update({{QStringLiteral("limiterCeilingDb"), -1.3}});
        QCOMPARE(audio->settings().limiterCeilingDb, -1.5);
        audio->update({{QStringLiteral("limiterCeilingDb"), -2.2}});
        QCOMPARE(audio->settings().limiterCeilingDb, -2.0);
    }

    void limiterRoundTripInPreset()
    {
        Project project;
        project.name = QStringLiteral("Evento");
        project.audio.limiter = true;
        project.audio.limiterCeilingDb = -4.5;

        Project loaded;
        QString error;
        QVERIFY(ProjectSerializer::fromJson(ProjectSerializer::toJson(project), &loaded, &error, nullptr));
        QVERIFY(loaded.audio.limiter);
        QCOMPARE(loaded.audio.limiterCeilingDb, -4.5);
        QCOMPARE(loaded.audio, project.audio);
    }

    // Preset de antes do limiter: desligado e no teto padrão, o som não muda.
    void limiterMissingInOldPresetIsOffAtMinusOne()
    {
        const Project loaded = loadWithAudio(QJsonObject{{QStringLiteral("referenceDb"), -20}});
        QVERIFY(!loaded.audio.limiter);
        QCOMPARE(loaded.audio.limiterCeilingDb, -1.0);
    }

    void limiterWrongTypesInPresetStayInRange()
    {
        const Project loaded = loadWithAudio(QJsonObject{{QStringLiteral("limiter"), QJsonArray{}},
                                                         {QStringLiteral("limiterCeilingDb"), QStringLiteral("alto")}});
        QVERIFY(!loaded.audio.limiter);
        QVERIFY(loaded.audio.limiterCeilingDb >= AudioSettings::MinLimiterCeilingDb);
        QVERIFY(loaded.audio.limiterCeilingDb <= AudioSettings::MaxLimiterCeilingDb);

        const Project low = loadWithAudio(QJsonObject{{QStringLiteral("limiter"), true},
                                                      {QStringLiteral("limiterCeilingDb"), -60}});
        QVERIFY(low.audio.limiter);
        QCOMPARE(low.audio.limiterCeilingDb, AudioSettings::MinLimiterCeilingDb);
    }

    // --- Vídeo ---

    // A troca vai ao motor com os inputs abertos e não reabre o projeto.
    void videoResolutionChangeGoesToEngine()
    {
        QSignalSpy changed(video, &VideoSettingsController::changed);
        video->setResolution(1280, 720);

        QCOMPARE(engine->videoFormatCalls.size(), 1);
        QCOMPARE(engine->videoFormatCalls.last().first.height, 720);
        QCOMPARE(engine->videoFormatCalls.last().second.size(), 2);
        QVERIFY(engine->loadedProjects.isEmpty());
        QCOMPARE(changed.count(), 1);
        QCOMPARE(video->format().label(), QStringLiteral("720p30"));
    }

    void videoFrameRateChangeGoesToEngine()
    {
        video->setFrameRate(59.94);
        QCOMPARE(engine->videoFormatCalls.size(), 1);
        QCOMPARE(video->format().label(), QStringLiteral("1080p59.94"));
    }

    // Placa que não aceita 4K: o formato anterior continua na tela e no preset.
    void videoRefusedByEngineKeepsPrevious()
    {
        engine->refuseVideoFormat = true;
        QSignalSpy changed(video, &VideoSettingsController::changed);
        video->setResolution(3840, 2160);

        QCOMPARE(engine->videoFormatCalls.size(), 1);
        QCOMPARE(changed.count(), 0);
        QCOMPARE(video->format().height, 1080);
    }

    // Preset com formato que o motor recusou ao abrir: vale o que o motor manteve.
    void videoFollowsFormatKeptByEngine()
    {
        video->reset({3840, 2160, 30.0});
        emit engine->videoFormatChanged(VideoFormat{});
        QCOMPARE(video->format().height, 1080);
    }

    void videoInvalidFormatIgnored()
    {
        video->setResolution(1000, 700);
        video->setFrameRate(12.0);
        video->setFrameRate(30.0); // igual ao atual
        QVERIFY(engine->videoFormatCalls.isEmpty());
    }

    void videoLockedWhileRecording()
    {
        QSignalSpy locked(video, &VideoSettingsController::lockedChanged);
        output->toggleRecording();
        QVERIFY(video->locked());
        QCOMPARE(locked.count(), 1);

        video->setResolution(1280, 720);
        QVERIFY(engine->videoFormatCalls.isEmpty());
        QCOMPARE(video->format().height, 1080);

        output->toggleRecording();
        QVERIFY(!video->locked());
        video->setResolution(1280, 720);
        QCOMPARE(engine->videoFormatCalls.size(), 1);
    }

    // NOTIFY só quando o valor muda: parar a gravação com o telão no ar não destrava.
    void videoLockedChangedOnlyWhenValueChanges()
    {
        QSignalSpy locked(video, &VideoSettingsController::lockedChanged);
        output->toggleRecording();
        output->setFullscreenOutput(true);
        QCOMPARE(locked.count(), 1);

        output->toggleRecording();
        QVERIFY(video->locked());
        QCOMPARE(locked.count(), 1);

        output->setFullscreenOutput(false);
        QVERIFY(!video->locked());
        QCOMPARE(locked.count(), 2);
    }

    // Telão no ar sem gravar nem transmitir: trocar o formato faria a imagem piscar.
    void videoLockedWithScreenOutput()
    {
        QSignalSpy locked(video, &VideoSettingsController::lockedChanged);
        output->setFullscreenOutput(true);
        QVERIFY(video->locked());
        QCOMPARE(locked.count(), 1);

        video->setFrameRate(60.0);
        QVERIFY(engine->videoFormatCalls.isEmpty());

        output->setFullscreenOutput(false);
        QVERIFY(!video->locked());
    }

    void videoLockedWithExternalOutputActive()
    {
        QSignalSpy locked(video, &VideoSettingsController::lockedChanged);
        externals->setActive(2, true); // NDI
        QVERIFY(video->locked());
        QCOMPARE(locked.count(), 1);

        video->setResolution(1280, 720);
        QVERIFY(engine->videoFormatCalls.isEmpty());

        externals->setActive(2, false);
        QVERIFY(!video->locked());
        QCOMPARE(locked.count(), 2);
    }

    void videoResetDoesNotGoToEngine()
    {
        QSignalSpy changed(video, &VideoSettingsController::changed);
        video->reset({1280, 720, 60.0});
        QCOMPARE(changed.count(), 1);
        QVERIFY(engine->videoFormatCalls.isEmpty());
        video->reset({1280, 720, 60.0});
        QCOMPARE(changed.count(), 1);
    }

    // --- Vídeo: processamento (redimensionamento, decodificação por hardware) ---

    void scaleQualityGoesToEngine()
    {
        QSignalSpy changed(video, &VideoSettingsController::processingChanged);
        video->setScaleQuality(QStringLiteral("lanczos"));

        QCOMPARE(engine->videoProcessingCalls.size(), 1);
        QCOMPARE(engine->videoProcessingCalls.last().first.scaleQuality, VideoProcessing::ScaleQuality::Lanczos);
        QCOMPARE(engine->videoProcessingCalls.last().second.size(), 2); // as fontes a refazer
        QVERIFY(engine->loadedProjects.isEmpty());
        QCOMPARE(changed.count(), 1);
        QCOMPARE(video->processingMap().value(QStringLiteral("scaleQuality")).toString(), QStringLiteral("lanczos"));
    }

    void hardwareDecodingGoesToEngine()
    {
        video->setHardwareDecoding(false);
        QCOMPARE(engine->videoProcessingCalls.size(), 1);
        QVERIFY(!engine->videoProcessingCalls.last().first.hardwareDecoding);
        QVERIFY(!video->processing().hardwareDecoding);
    }

    void unknownOrSameProcessingIgnored()
    {
        video->setScaleQuality(QStringLiteral("super"));
        video->setScaleQuality(QStringLiteral("bicubic")); // igual ao atual
        video->setHardwareDecoding(true);                  // igual ao atual
        QVERIFY(engine->videoProcessingCalls.isEmpty());
    }

    // O motor recusou (a placa não refez o vídeo): fica o anterior, sem aviso de mudança.
    void processingRefusedByEngineKeepsPrevious()
    {
        engine->refuseVideoProcessing = true;
        QSignalSpy changed(video, &VideoSettingsController::processingChanged);
        video->setScaleQuality(QStringLiteral("bilinear"));

        QCOMPARE(engine->videoProcessingCalls.size(), 1);
        QCOMPARE(changed.count(), 0);
        QCOMPARE(video->processing().scaleQuality, VideoProcessing::ScaleQuality::Bicubic);
    }

    // Trocar o filtro refaz o vídeo como a troca de formato: travado com algo no ar.
    void processingLockedWhileOnAir()
    {
        output->toggleRecording();
        video->setScaleQuality(QStringLiteral("lanczos"));
        video->setHardwareDecoding(false);
        QVERIFY(engine->videoProcessingCalls.isEmpty());

        output->toggleRecording();
        externals->setActive(2, true);
        video->setScaleQuality(QStringLiteral("lanczos"));
        QVERIFY(engine->videoProcessingCalls.isEmpty());
    }

    void processingResetDoesNotGoToEngine()
    {
        QSignalSpy changed(video, &VideoSettingsController::processingChanged);
        video->resetProcessing({VideoProcessing::ScaleQuality::Bilinear, false});
        QCOMPARE(changed.count(), 1);
        QVERIFY(engine->videoProcessingCalls.isEmpty());
        emit engine->videoProcessingChanged(VideoProcessing{}); // motor recusou o do preset
        QCOMPARE(video->processing(), VideoProcessing{});
    }

    // Só a decodificação por hardware é lida ao criar a fonte, e só vídeos e listas a usam:
    // trocar o filtro não derruba câmeras, NDI, textos nem slides.
    void onlyVideoAndListAreRebuiltForHardwareDecoding()
    {
        const VideoProcessing before;
        VideoProcessing sharper = before;
        sharper.scaleQuality = VideoProcessing::ScaleQuality::Lanczos;
        VideoProcessing software = before;
        software.hardwareDecoding = false;

        QList<InputKind::Value> rebuilt;
        for (int k = InputKind::Camera; k <= InputKind::Plugin; ++k) {
            const auto kind = static_cast<InputKind::Value>(k);
            QVERIFY(!sharper.needsNewSource(kind, before));
            if (software.needsNewSource(kind, before))
                rebuilt.append(kind);
        }
        QCOMPARE(rebuilt, (QList<InputKind::Value>{InputKind::Video, InputKind::List}));
        QVERIFY(!before.needsNewSource(InputKind::Video, before));
    }

    void gpuNameComesFromEngine()
    {
        QCOMPARE(video->gpuName(), QStringLiteral("GPU de teste"));
    }

    // --- Áudio: saída de monitoramento que some e volta ---

    void audioMissingMonitorOnOpenWarnsOperator()
    {
        QSignalSpy errors(audio, &AudioSettingsController::errorOccurred);
        AudioSettings saved;
        saved.monitorDevice = QStringLiteral("interface-de-outro-computador");
        audio->reset(saved);
        QCOMPARE(errors.count(), 1);

        AudioSettings here;
        here.monitorDevice = QStringLiteral("usb-1-2");
        audio->reset(here);
        QCOMPARE(errors.count(), 1);
    }

    void audioMonitorUnpluggedAndBackIsReapplied()
    {
        audio->update({{QStringLiteral("monitorDevice"), QStringLiteral("usb-1-2")}});
        QSignalSpy errors(audio, &AudioSettingsController::errorOccurred);
        QSignalSpy devices(audio, &AudioSettingsController::devicesChanged);
        const QList<DeviceInfo> plugged = engine->outputDevices;

        engine->outputDevices.clear();
        audio->refreshDevices();
        QCOMPARE(errors.count(), 1);
        QCOMPARE(engine->reapplyMonitoringCalls, 1);
        QVERIFY(audio->outputDevices().last().toMap().value(QStringLiteral("missing")).toBool());

        audio->refreshDevices(); // continua fora: não repete o aviso
        QCOMPARE(errors.count(), 1);
        QCOMPARE(engine->reapplyMonitoringCalls, 1);

        engine->outputDevices = plugged;
        audio->refreshDevices();
        QCOMPARE(engine->reapplyMonitoringCalls, 2);
        QCOMPARE(errors.count(), 1);
        QCOMPARE(devices.count(), 3);
    }

    void audioChoosingSameMonitorAgainReapplies()
    {
        audio->update({{QStringLiteral("monitorDevice"), QStringLiteral("usb-1-2")}});
        const qsizetype calls = engine->audioSettingsCalls.size();

        audio->update({{QStringLiteral("monitorDevice"), QStringLiteral("usb-1-2")}});
        QCOMPARE(engine->reapplyMonitoringCalls, 1);
        QCOMPARE(engine->audioSettingsCalls.size(), calls);

        audio->update({{QStringLiteral("mono"), true}}); // outros campos não mexem no monitor
        QCOMPARE(engine->reapplyMonitoringCalls, 1);
    }

    void audioNoMonitorNeverWarns()
    {
        QSignalSpy errors(audio, &AudioSettingsController::errorOccurred);
        engine->outputDevices.clear();
        audio->refreshDevices();
        audio->update({{QStringLiteral("monitorDevice"), QString()}});
        QCOMPARE(errors.count(), 0);
        QCOMPARE(engine->reapplyMonitoringCalls, 0);
    }
};

QTEST_GUILESS_MAIN(TestAudioVideoSettings)
#include "tst_audiovideosettings.moc"

#include "AudioSettingsController.h"
#include "DemoProject.h"
#include "FakeEngine.h"
#include "InputModel.h"
#include "InputsController.h"
#include "OverlayController.h"
#include "ProjectSerializer.h"
#include "SwitcherController.h"

#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>

#include <algorithm>

using namespace fourclip;
using fourclip::test::FakeEngine;

// Configurações › Áudio › padrões de novos inputs: guardados no preset, aplicados ao criar.
class TestNewInputAudio : public QObject
{
    Q_OBJECT

private:
    FakeEngine *engine = nullptr;
    AudioSettingsController *audio = nullptr;
    InputModel *inputs = nullptr;
    SwitcherController *switcher = nullptr;
    OverlayController *overlays = nullptr;
    InputsController *library = nullptr;
    QTemporaryDir videos;

    void useAudioDefaults() { library->setNewInputAudio([this] { return audio->settings().newInputs; }); }
    void muteNewCameras(bool on) { audio->update({{QStringLiteral("muteNewCameras"), on}}); }
    bool draftMuted(InputKind::Value kind) const
    {
        return library->newDraft(int(kind)).value(QStringLiteral("muted")).toBool();
    }

    // Rascunho novo de vídeo com um arquivo que existe (o add confere).
    QVariantMap videoDraft() const
    {
        const QString file = videos.filePath(QStringLiteral("abertura.mp4"));
        QFile touch(file);
        if (!touch.open(QIODevice::WriteOnly))
            qWarning() << "não criou" << file;
        QVariantMap draft = library->newDraft(int(InputKind::Video));
        draft.insert(QStringLiteral("settings"), QVariantMap{{QStringLiteral("file"), file}});
        return draft;
    }

    // Rascunho novo de câmera, como o diálogo manda depois de escolher o dispositivo.
    QVariantMap filledCameraDraft() const
    {
        QVariantMap draft = library->newDraft(int(InputKind::Camera));
        draft.insert(QStringLiteral("settings"), QVariantMap{{QStringLiteral("device"), QStringLiteral("cam-1")}});
        draft.insert(QStringLiteral("sourceLabel"), QStringLiteral("Câmera 1"));
        return draft;
    }

private slots:
    void init()
    {
        engine = new FakeEngine(this);
        audio = new AudioSettingsController(engine, this);
        inputs = new InputModel(this);
        inputs->setInputs(makeDemoProject().inputs);
        switcher = new SwitcherController(engine, inputs, new TransitionsController(this), this);
        overlays = new OverlayController(engine, inputs, this);
        library = new InputsController(engine, inputs, switcher, overlays, this);
    }

    void cleanup()
    {
        delete library;
        delete overlays;
        delete switcher;
        delete inputs;
        delete audio;
        delete engine;
    }

    // --- Configurações ---

    // Preset novo: câmeras e NDI nascem mudas (o som costuma vir da mesa).
    void newPresetDefaultsMuteCameras()
    {
        QVERIFY(audio->settings().newInputs.followVideo);
        QVERIFY(audio->settings().newInputs.muteCameras);
    }

    void newInputDefaultsUpdateAndNotify()
    {
        QSignalSpy changed(audio, &AudioSettingsController::changed);
        audio->update({{QStringLiteral("newInputsFollowVideo"), false}, {QStringLiteral("muteNewCameras"), true}});

        QCOMPARE(changed.count(), 1);
        QVERIFY(!audio->settings().newInputs.followVideo);
        QVERIFY(audio->settings().newInputs.muteCameras);
        QVERIFY(audio->settingsMap().value(QStringLiteral("muteNewCameras")).toBool());

        audio->update({{QStringLiteral("muteNewCameras"), true}}); // mesmo valor
        QCOMPARE(changed.count(), 1);
    }

    // Só valem ao criar um input: o mixer do motor não é reaplicado.
    void newInputDefaultsDoNotGoToEngine()
    {
        muteNewCameras(true);
        audio->update({{QStringLiteral("newInputsFollowVideo"), false}});
        QVERIFY(engine->audioSettingsCalls.isEmpty());

        audio->update({{QStringLiteral("mono"), true}});
        QCOMPARE(engine->audioSettingsCalls.size(), 1);
    }

    void newInputDefaultsRoundTripInPreset()
    {
        Project project;
        project.name = QStringLiteral("Evento");
        project.audio.newInputs = {false, true};

        Project loaded;
        QString error;
        QVERIFY(ProjectSerializer::fromJson(ProjectSerializer::toJson(project), &loaded, &error, nullptr));
        QCOMPARE(loaded.audio.newInputs, project.audio.newInputs);
    }

    // Preset de antes destes padrões: o bloco de áudio sem as chaves.
    void oldPresetWithoutNewInputDefaultsKeepsBehaviour()
    {
        Project project;
        project.name = QStringLiteral("Evento");
        QJsonObject root = QJsonDocument::fromJson(ProjectSerializer::toJson(project)).object();
        QJsonObject audioBlock = root.value(QStringLiteral("audioSettings")).toObject();
        audioBlock.remove(QStringLiteral("newInputsFollowVideo"));
        audioBlock.remove(QStringLiteral("muteNewCameras"));
        root.insert(QStringLiteral("audioSettings"), audioBlock);

        Project loaded;
        QString error;
        QVERIFY(ProjectSerializer::fromJson(QJsonDocument(root).toJson(), &loaded, &error, nullptr));
        // Câmeras com som, como eram antes desta opção.
        QCOMPARE(loaded.audio.newInputs, (NewInputAudio{.followVideo = true, .muteCameras = false}));
    }

    void restoreDefaultsResetsNewInputDefaults()
    {
        audio->update({{QStringLiteral("newInputsFollowVideo"), false}, {QStringLiteral("muteNewCameras"), true}});
        audio->restoreDefaults();
        QCOMPARE(audio->settings().newInputs, NewInputAudio{});
    }

    // Abrir outro preset (AppController::openProject → reset): vale o padrão do preset novo.
    void presetSwitchUsesNewPresetDefaults()
    {
        useAudioDefaults();
        muteNewCameras(false);
        AudioSettings mutesCameras;
        mutesCameras.newInputs.muteCameras = true;
        QSignalSpy changed(audio, &AudioSettingsController::changed);

        audio->reset(mutesCameras);
        QCOMPARE(changed.count(), 1);
        QVERIFY(draftMuted(InputKind::Camera));

        AudioSettings keepsSound;
        keepsSound.newInputs.muteCameras = false;
        audio->reset(keepsSound);
        QCOMPARE(changed.count(), 2);
        QVERIFY(!draftMuted(InputKind::Camera));
    }

    // O mixer só olha o resto: os padrões de inputs novos não contam para reaplicá-lo.
    void sameForEngineIgnoresOnlyNewInputDefaults()
    {
        AudioSettings a;
        AudioSettings b;
        b.newInputs = {false, true};
        QVERIFY(a.sameForEngine(b));
        b.mono = true;
        QVERIFY(!a.sameForEngine(b));
    }

    // --- Criação de inputs ---

    void newCameraDraftIsMutedWhenDefaultSays()
    {
        useAudioDefaults();
        muteNewCameras(true);

        QVERIFY(draftMuted(InputKind::Camera));
        QVERIFY(draftMuted(InputKind::Network));
        QVERIFY(!draftMuted(InputKind::Stream)); // evento remoto: costuma ter som próprio
        QVERIFY(!draftMuted(InputKind::Video));
        QVERIFY(!draftMuted(InputKind::Browser));
    }

    void newCameraDraftNotMutedWhenDefaultOff()
    {
        useAudioDefaults();
        muteNewCameras(false);
        QVERIFY(!draftMuted(InputKind::Camera));
        QVERIFY(!draftMuted(InputKind::Network));
    }

    void addedCameraStartsMutedInModelAndEngine()
    {
        useAudioDefaults();
        muteNewCameras(true);

        const int id = library->add(filledCameraDraft());

        QVERIFY(id != NoInput);
        QVERIFY(inputs->find(id)->muted);
        QCOMPARE(engine->lastAddedInput.id, id);
        QVERIFY(engine->lastAddedInput.muted);
    }

    void newDraftWithoutDefaultsSourceKeepsToday()
    {
        QVERIFY(!draftMuted(InputKind::Camera));
        const int id = library->add(filledCameraDraft());
        QVERIFY(!inputs->find(id)->muted);
    }

    // Música solta nasce "Sempre ligado" e sem repetir; o vídeo fica com o modo do rascunho; motor
    // sem "Sempre ligado": todos seguem o vídeo.
    void audioFilesAreBornAlwaysOn()
    {
        Input hymn;
        hymn.kind = InputKind::Video;
        hymn.settings = {{QStringLiteral("file"), QStringLiteral("/musicas/Hino 42.mp3")}, {QStringLiteral("loop"), true}};
        Input opening = hymn;
        opening.settings.insert(QStringLiteral("file"), QStringLiteral("/videos/abertura.mp4"));
        opening.settings.insert(QStringLiteral("loop"), true);
        Input withoutEngine = hymn;
        withoutEngine.audio.mode = InputAudio::Mode::AlwaysOn;

        NewInputAudio::applyMediaDefaults(hymn, true);
        NewInputAudio::applyMediaDefaults(opening, true);
        NewInputAudio::applyMediaDefaults(withoutEngine, false);
        QCOMPARE(hymn.audio.mode, InputAudio::Mode::AlwaysOn);
        QVERIFY(!hymn.settings.value(QStringLiteral("loop")).toBool());
        QCOMPARE(opening.audio.mode, InputAudio::Mode::FollowVideo); // o do rascunho
        QVERIFY(opening.settings.value(QStringLiteral("loop")).toBool());
        QCOMPARE(withoutEngine.audio.mode, InputAudio::Mode::FollowVideo);
    }

    // Vídeo e lista tocam pelo ▶ fora do ar, como no vMix; câmera, NDI e o resto seguem o vídeo.
    void newDraftModeFollowsKind()
    {
        const auto modeOf = [this](InputKind::Value kind) {
            const QVariantMap audioMap = library->newDraft(int(kind)).value(QStringLiteral("audio")).toMap();
            return audioMap.value(QStringLiteral("audioMode")).toString();
        };
        QCOMPARE(modeOf(InputKind::Video), QStringLiteral("alwaysOn"));
        QCOMPARE(modeOf(InputKind::List), QStringLiteral("alwaysOn"));
        QCOMPARE(modeOf(InputKind::Camera), QStringLiteral("followVideo"));
        QCOMPARE(modeOf(InputKind::Network), QStringLiteral("followVideo"));
        QCOMPARE(modeOf(InputKind::Stream), QStringLiteral("followVideo"));
        QCOMPARE(modeOf(InputKind::Browser), QStringLiteral("followVideo"));
    }

    void addedVideoPlaysOffAirInModelAndEngine()
    {
        const int id = library->add(videoDraft());
        QVERIFY(id != NoInput);
        QCOMPARE(inputs->find(id)->audio.mode, InputAudio::Mode::AlwaysOn);
        QCOMPARE(engine->lastAddedInput.audio.mode, InputAudio::Mode::AlwaysOn);
    }

    // A cópia de um vídeo que o operador pôs em "Segue o vídeo" continua assim.
    void copyKeepsChosenMode()
    {
        QVariantMap draft = videoDraft();
        QVariantMap audioMap = draft.value(QStringLiteral("audio")).toMap();
        audioMap.insert(QStringLiteral("audioMode"), QStringLiteral("followVideo"));
        draft.insert(QStringLiteral("audio"), audioMap);
        const int id = library->add(draft);
        QVERIFY(inputs->find(id));
        QCOMPARE(inputs->find(id)->audio.mode, InputAudio::Mode::FollowVideo);
    }

    void engineWithoutAlwaysOnKeepsFollowVideo()
    {
        engine->alwaysOnAudio = false;
        const int id = library->add(videoDraft());
        QVERIFY(inputs->find(id));
        QCOMPARE(inputs->find(id)->audio.mode, InputAudio::Mode::FollowVideo);
    }

    // Preset de antes do "Sempre ligado" (inputs sem audioMode): vale o padrão do tipo, então o
    // vídeo do "Evento de domingo" toca pelo ▶. O modo gravado continua valendo.
    void oldPresetWithoutModeUsesKindDefault()
    {
        Project project = makeDemoProject();
        QJsonObject root = QJsonDocument::fromJson(ProjectSerializer::toJson(project)).object();
        QJsonArray stripped;
        for (const QJsonValue &value : root.value(QStringLiteral("inputs")).toArray()) {
            QJsonObject json = value.toObject();
            QJsonObject audioJson = json.value(QStringLiteral("audio")).toObject();
            audioJson.remove(QStringLiteral("audioMode"));
            if (json.value(QStringLiteral("id")).toInt() == 7) // a lista foi gravada seguindo o vídeo
                audioJson.insert(QStringLiteral("audioMode"), QStringLiteral("followVideo"));
            json.insert(QStringLiteral("audio"), audioJson);
            stripped.append(json);
        }
        root.insert(QStringLiteral("inputs"), stripped);

        Project loaded;
        QString error;
        QVERIFY(ProjectSerializer::fromJson(QJsonDocument(root).toJson(), &loaded, &error));
        const auto modeOf = [&loaded](InputId id) {
            return std::find_if(loaded.inputs.cbegin(), loaded.inputs.cend(), [id](const Input &i) { return i.id == id; })
                ->audio.mode;
        };
        QCOMPARE(modeOf(6), InputAudio::Mode::AlwaysOn);    // vídeo
        QCOMPARE(modeOf(7), InputAudio::Mode::FollowVideo); // lista com o modo gravado
        QCOMPARE(modeOf(1), InputAudio::Mode::FollowVideo); // câmera
        QCOMPARE(modeOf(4), InputAudio::Mode::FollowVideo); // título
    }

    void demoProjectVideoAndListPlayOffAir()
    {
        for (const Input &input : makeDemoProject().inputs)
            QCOMPARE(input.audio.mode, InputAudio::defaultModeFor(input.kind));
        QCOMPARE(InputAudio::defaultModeFor(InputKind::List), InputAudio::Mode::AlwaysOn);
    }

    void changingDefaultsDoesNotTouchExistingInputs()
    {
        useAudioDefaults();
        muteNewCameras(true);

        for (const Input &input : inputs->inputs())
            QCOMPARE(input.muted, input.id == 6); // só a vinheta já era muda no exemplo
        QVERIFY(engine->inputMuteCalls.isEmpty());
    }

    // A cópia mantém o som do original, não o padrão de câmeras novas.
    void duplicateKeepsOriginalMuteNotDefaults()
    {
        useAudioDefaults();
        muteNewCameras(true);

        const int copy = library->duplicate(1);

        QVERIFY(copy != NoInput);
        QVERIFY(!inputs->find(copy)->muted);
    }
};

QTEST_GUILESS_MAIN(TestNewInputAudio)
#include "tst_newinputaudio.moc"

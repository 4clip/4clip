#include "AudioSettingsController.h"
#include "DemoProject.h"
#include "FakeEngine.h"
#include "InputModel.h"
#include "InputsController.h"
#include "OverlayController.h"
#include "ProjectSerializer.h"
#include "SwitcherController.h"

#include <QJsonDocument>
#include <QJsonObject>
#include <QSignalSpy>
#include <QTest>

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

    void useAudioDefaults() { library->setNewInputAudio([this] { return audio->settings().newInputs; }); }
    void muteNewCameras(bool on) { audio->update({{QStringLiteral("muteNewCameras"), on}}); }
    bool draftMuted(InputKind::Value kind) const
    {
        return library->newDraft(int(kind)).value(QStringLiteral("muted")).toBool();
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

    // Música solta nasce "Sempre ligado" e sem repetir; vídeo com imagem segue o vídeo.
    void audioFilesAreBornAlwaysOn()
    {
        Input hymn;
        hymn.kind = InputKind::Video;
        hymn.settings = {{QStringLiteral("file"), QStringLiteral("/musicas/Hino 42.mp3")}, {QStringLiteral("loop"), true}};
        Input opening = hymn;
        opening.settings.insert(QStringLiteral("file"), QStringLiteral("/videos/abertura.mp4"));
        Input withoutEngine = hymn;

        NewInputAudio::applyToAudioFile(hymn, true);
        NewInputAudio::applyToAudioFile(opening, true);
        NewInputAudio::applyToAudioFile(withoutEngine, false);
        QCOMPARE(hymn.audio.mode, InputAudio::Mode::AlwaysOn);
        QVERIFY(!hymn.settings.value(QStringLiteral("loop")).toBool());
        QCOMPARE(opening.audio.mode, InputAudio::Mode::FollowVideo);
        QCOMPARE(withoutEngine.audio.mode, InputAudio::Mode::FollowVideo);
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

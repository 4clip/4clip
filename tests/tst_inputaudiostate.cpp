#include "FakeEngine.h"
#include "InputAudioController.h"
#include "InputAudioModel.h"
#include "InputAudioState.h"
#include "InputMeterFeed.h"
#include "InputModel.h"
#include "InputStripFilterModel.h"
#include "OverlayController.h"
#include "ProjectSerializer.h"
#include "SwitcherController.h"
#include "TransitionsController.h"

#include <QSettings>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>

using namespace fourclip;
using fourclip::test::FakeEngine;

namespace {

constexpr InputId Camera = 1;
constexpr InputId Opening = 2; // vídeo
constexpr InputId Logo = 3;    // imagem: sem som, sem faixa
constexpr InputId Hymn = 4;    // vídeo (áudio solto)

Input makeInput(InputId id, InputKind::Value kind, const QString &name)
{
    Input input;
    input.id = id;
    input.kind = kind;
    input.name = name;
    return input;
}

InputAudioLevel sounding(InputId input)
{
    InputAudioLevel level;
    level.input = input;
    level.leftDb = -12.0;
    level.rightDb = -13.0;
    level.hasAudio = true;
    return level;
}

} // namespace

// "Som no ar" dos inputs (InputSound, InputAudioState): a regra única de NO AR, TOCANDO FORA
// DO AR, MUDO e PARADO; as faixas do mixer só para inputs com som; o resumo do cabeçalho; o
// volume e o modo do som (InputAudioController) e o filtro das faixas lembrado no computador.
class TestInputAudioState : public QObject
{
    Q_OBJECT

private:
    FakeEngine *engine = nullptr;
    InputModel *inputs = nullptr;
    SwitcherController *switcher = nullptr;
    OverlayController *overlays = nullptr;
    InputMeterFeed *meters = nullptr;
    InputAudioState *state = nullptr;
    QTemporaryDir dir;
    QSettings *settings = nullptr;
    InputAudioController *controller = nullptr;

    void play(const QList<InputId> &ids)
    {
        QList<InputAudioLevel> levels;
        for (InputId id : ids)
            levels.append(sounding(id));
        emit engine->inputAudioLevels(levels);
    }

    int stripRole(InputId id, int role) const
    {
        const InputAudioModel *strips = state->strips();
        return strips->data(strips->index(strips->rowOf(id)), role).toInt();
    }

private slots:
    void init()
    {
        engine = new FakeEngine(this);
        inputs = new InputModel(this);
        inputs->setInputs({makeInput(Camera, InputKind::Camera, QStringLiteral("Púlpito")),
                           makeInput(Opening, InputKind::Video, QStringLiteral("Abertura")),
                           makeInput(Logo, InputKind::Image, QStringLiteral("Logo")),
                           makeInput(Hymn, InputKind::Video, QStringLiteral("Hino 42"))});
        switcher = new SwitcherController(engine, inputs, new TransitionsController(this), this);
        overlays = new OverlayController(engine, inputs, this);
        meters = new InputMeterFeed(engine, inputs, this);
        state = new InputAudioState({inputs, switcher, overlays, meters}, this);
        settings = new QSettings(dir.filePath(QStringLiteral("s.ini")), QSettings::IniFormat, this);
        controller = new InputAudioController({engine, inputs, state->strips(), state, settings}, this);
        switcher->reset(Camera, Opening);
    }

    void cleanup()
    {
        delete controller;
        delete state;
        delete meters;
        delete overlays;
        delete switcher;
        delete inputs;
        delete settings;
        delete engine;
    }

    void stripsOnlyForInputsWithSound()
    {
        QCOMPARE(state->strips()->ids(), (QList<InputId>{Camera, Opening, Hymn}));
        // Todos os inputs com faixa têm o medidor pedido ao motor.
        QCOMPARE(engine->meteredInputs.constLast(), (QList<InputId>{Camera, Opening, Hymn}));
    }

    void followVideoInProgramIsOnAir()
    {
        QCOMPARE(state->state(Camera), InputSound::OnAir);
        QVERIFY(!state->isOffScreen(Camera));
        QCOMPARE(state->onAirNames(), QStringList{QStringLiteral("Púlpito")});
    }

    void playingOutOfAirIsHeld()
    {
        QCOMPARE(state->state(Opening), InputSound::Silent); // parado
        play({Opening});
        QCOMPARE(state->state(Opening), InputSound::Held);
        QCOMPARE(stripRole(Opening, InputAudioModel::SoundStateRole), int(InputSound::Held));
        QCOMPARE(state->onAirCount(), 1); // só o program
    }

    void overlaySoundIsOnAirOffScreen()
    {
        QSignalSpy summary(state, &InputAudioState::summaryChanged);
        overlays->toggle(0, Hymn);
        QCOMPARE(state->state(Hymn), InputSound::OnAir);
        QVERIFY(state->isOffScreen(Hymn));
        QCOMPARE(state->offScreenCount(), 1);
        QCOMPARE(state->onAirCount(), 2);
        QCOMPARE(summary.count(), 1);
        QVERIFY(stripRole(Hymn, InputAudioModel::OffScreenRole));
    }

    void programAndOverlayCountOnce()
    {
        overlays->toggle(0, Camera);
        QCOMPARE(state->onAirCount(), 1);
        QVERIFY(!state->isOffScreen(Camera));
    }

    void mutedWins()
    {
        inputs->toggleMute(Camera);
        QCOMPARE(state->state(Camera), InputSound::Muted);
        QCOMPARE(state->onAirCount(), 0);
    }

    void faderAtTheBottomIsNotOnAir()
    {
        controller->setVolume(Camera, -100.0);
        QCOMPARE(inputs->find(Camera)->audio.volumeDb, AudioVolume::MinDb);
        QCOMPARE(state->state(Camera), InputSound::Silent);
        play({Camera});
        QCOMPARE(state->state(Camera), InputSound::Held);
    }

    void alwaysOnSoundsOnlyWithSound()
    {
        Input hymn = *inputs->find(Hymn);
        hymn.audio.mode = InputAudio::Mode::AlwaysOn;
        inputs->replace(hymn);
        QCOMPARE(state->state(Hymn), InputSound::Silent);
        play({Hymn});
        QCOMPARE(state->state(Hymn), InputSound::OnAir);
        QVERIFY(state->isOffScreen(Hymn));
    }

    void volumeGoesToTheEngineRounded()
    {
        controller->setVolume(Opening, -3.04);
        QCOMPARE(inputs->find(Opening)->audio.volumeDb, -3.0);
        QCOMPARE(engine->audioCalls.constLast().first, Opening);
        QCOMPARE(engine->audioCalls.constLast().second.volumeDb, -3.0);
        QCOMPARE(stripRole(Opening, InputAudioModel::VolumeDbRole), -3);
        const int calls = int(engine->audioCalls.size());
        controller->setVolume(Opening, -3.01); // o mesmo valor arredondado: nada
        controller->setVolume(99, -3.0);
        QCOMPARE(engine->audioCalls.size(), calls);
    }

    void alwaysOnIsRefusedWithoutEngineSupport()
    {
        engine->alwaysOnAudio = false;
        QVERIFY(!controller->alwaysOnAvailable());
        QVERIFY(!controller->setMode(Hymn, int(InputAudio::Mode::AlwaysOn)));
        QCOMPARE(inputs->find(Hymn)->audio.mode, InputAudio::Mode::FollowVideo);
        QVERIFY(controller->setMode(Hymn, int(InputAudio::Mode::FollowVideo)));
        QVERIFY(!controller->setMode(Hymn, 7));
    }

    void alwaysOnGoesToTheEngine()
    {
        QVERIFY(controller->alwaysOnAvailable());
        QVERIFY(controller->setMode(Hymn, int(InputAudio::Mode::AlwaysOn)));
        QCOMPARE(inputs->find(Hymn)->audio.mode, InputAudio::Mode::AlwaysOn);
        QCOMPARE(engine->audioCalls.constLast().first, Hymn);
        QCOMPARE(engine->audioCalls.constLast().second.mode, InputAudio::Mode::AlwaysOn);
        QVERIFY(!inputs->find(Hymn)->muted); // nada no ar: não precisa entrar mudo
    }

    // Tocando fora do ar com a transmissão no ar: virar "Sempre ligado" soltaria o som de repente.
    void alwaysOnWhilePlayingOnAirEntersMuted()
    {
        controller->setOnAir(true);
        play({Hymn});
        QCOMPARE(state->state(Hymn), InputSound::Held);
        QSignalSpy muted(controller, &InputAudioController::enteredMuted);
        QSignalSpy notice(controller, &InputAudioController::noticeRaised);
        QVERIFY(controller->setMode(Hymn, int(InputAudio::Mode::AlwaysOn)));
        QVERIFY(inputs->find(Hymn)->muted);
        QCOMPARE(muted.count(), 1);
        QCOMPARE(notice.count(), 1);
        QCOMPARE(engine->inputMuteCalls.constLast(), qMakePair(Hymn, true));
        // Parado não vaza: entra com som.
        QVERIFY(controller->setMode(Opening, int(InputAudio::Mode::AlwaysOn)));
        QVERIFY(!inputs->find(Opening)->muted);
    }

    void alwaysOnSoundingOffScreenOnAirWarnsOnce()
    {
        QVERIFY(controller->setMode(Hymn, int(InputAudio::Mode::AlwaysOn)));
        QSignalSpy notice(controller, &InputAudioController::noticeRaised);
        play({Hymn});
        QCOMPARE(notice.count(), 0); // nada no ar
        controller->setOnAir(true);
        QCOMPARE(notice.count(), 1);
        QVERIFY(notice.constFirst().constFirst().toString().contains(QStringLiteral("Hino 42")));
        play({Hymn});
        controller->setOnAir(true);
        QCOMPARE(notice.count(), 1);
    }

    // Vídeo no padrão do tipo (toca pelo ▶ fora do ar) soando fora do program com a transmissão no
    // ar: avisa uma vez, com o nome dele. Cortado para o program, o som é o do ar: sem aviso.
    void videoPlayingOffProgramOnAirWarnsOnce()
    {
        QCOMPARE(InputAudio::defaultModeFor(InputKind::Video), InputAudio::Mode::AlwaysOn);
        QVERIFY(controller->setMode(Opening, int(InputAudio::defaultModeFor(InputKind::Video))));
        QVERIFY(controller->setMode(Hymn, int(InputAudio::defaultModeFor(InputKind::Video))));
        controller->setOnAir(true);
        QSignalSpy notice(controller, &InputAudioController::noticeRaised);
        switcher->cutDirect(Hymn);
        play({Hymn});
        QCOMPARE(notice.count(), 0); // no program
        play({Opening});
        QCOMPARE(notice.count(), 1);
        QVERIFY(notice.constFirst().constFirst().toString().contains(QStringLiteral("Abertura")));
        play({Opening});
        QCOMPARE(notice.count(), 1);
    }

    void filterKeepsOnAirAndIsRemembered()
    {
        QCOMPARE(controller->visibleStrips()->rowCount(), 3);
        controller->setStripFilter(InputStripFilterModel::OnAirOrPreview);
        QCOMPARE(controller->visibleStrips()->rowCount(), 2); // program e preview
        overlays->toggle(0, Hymn);
        QCOMPARE(controller->visibleStrips()->rowCount(), 3); // no ar nunca some
        controller->setStripFilter(InputStripFilterModel::NoStrips);
        QCOMPARE(controller->visibleStrips()->rowCount(), 0);
        InputAudioController again({engine, inputs, state->strips(), state, settings});
        QCOMPARE(again.stripFilter(), int(InputStripFilterModel::NoStrips));
    }

    void inputAudioSurvivesThePreset()
    {
        InputAudio audio;
        audio.volumeDb = -7.5;
        audio.mode = InputAudio::Mode::AlwaysOn;
        QCOMPARE(InputAudio::fromMap(audio.toMap()), audio);
        // Preset antigo: "Segue o vídeo" e 0 dB.
        const InputAudio old = InputAudio::fromMap({{QStringLiteral("gainDb"), 3.0}});
        QCOMPARE(old.mode, InputAudio::Mode::FollowVideo);
        QCOMPARE(old.volumeDb, 0.0);
        QCOMPARE(InputAudio::fromMap({{QStringLiteral("volumeDb"), 40.0}}).volumeDb, AudioVolume::MaxDb);
    }

    void newPresetsMuteCamerasOldOnesKeepTheirSound()
    {
        QVERIFY(AudioSettings().newInputs.muteCameras);
        QVERIFY(!AudioSettings::fromMap({{QStringLiteral("monitorDevice"), QString()}}).newInputs.muteCameras);
    }
};

QTEST_MAIN(TestInputAudioState)
#include "tst_inputaudiostate.moc"

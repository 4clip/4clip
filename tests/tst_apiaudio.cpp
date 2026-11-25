#include "ApiFunctions.h"
#include "ApiState.h"
#include "AudioModel.h"
#include "AudioRouting.h"
#include "AudioSettingsController.h"
#include "DemoProject.h"
#include "FakeEngine.h"
#include "InputModel.h"
#include "MediaController.h"
#include "MemorySecretStore.h"
#include "OutputController.h"
#include "OverlayController.h"
#include "RecordingController.h"
#include "StreamingController.h"
#include "SwitcherController.h"

#include <QJsonArray>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>

using namespace fourclip;
using fourclip::test::FakeEngine;

// Funções de áudio da API (nomes do vMix), permissão Áudio, áudio no state e o evento "audio".
// Mixer do projeto de exemplo: 1 Master, 2 Mic Púlpito, 3 Mic Coral, 4 Mesa banda.
class TestApiAudio : public QObject
{
    Q_OBJECT

private:
    static constexpr int MasterRow = 0;
    static constexpr int PulpitRow = 1;
    static constexpr int BandRow = 3;
    static constexpr int BusA = 1;

    QTemporaryDir dir;
    MemorySecretStore secrets;
    FakeEngine *engine = nullptr;
    InputModel *inputs = nullptr;
    SwitcherController *switcher = nullptr;
    OverlayController *overlays = nullptr;
    StreamingController *streaming = nullptr;
    RecordingController *recording = nullptr;
    OutputController *output = nullptr;
    MediaController *media = nullptr;
    AudioModel *channels = nullptr;
    AudioSettingsController *audioSettings = nullptr;
    AudioRouting *routing = nullptr;
    ApiFunctions *functions = nullptr;
    ApiState *state = nullptr;
    int lockedBus = -1; // bus que a trava recusa desligar (como se estivesse no ar)

    ApiTargets targets() const
    {
        return {inputs, switcher, overlays, output, media, nullptr, nullptr, {channels, routing, audioSettings}};
    }

    ApiResult run(const QString &name, const ApiParams &params = {})
    {
        return functions->execute(name, params, allApiPermissions());
    }
    ApiResult run(const QString &name, const QString &input, const QString &value = {})
    {
        ApiParams params{{QStringLiteral("input"), input}};
        if (!value.isNull())
            params.insert(QStringLiteral("value"), value);
        return run(name, params);
    }

    AudioChannel channel(int row) const { return channels->channels().at(row); }

private slots:
    void init()
    {
        engine = new FakeEngine(this);
        const Project demo = makeDemoProject();
        inputs = new InputModel(this);
        inputs->setInputs(demo.inputs);
        switcher = new SwitcherController(engine, inputs, new TransitionsController(this), this);
        overlays = new OverlayController(engine, inputs, this);
        streaming = new StreamingController(&secrets, keepChosenMix, this);
        recording = new RecordingController([] { return QStringLiteral("Evento"); }, {}, keepChosenMix, this);
        output = new OutputController(engine, streaming, recording, this);
        media = new MediaController(engine, inputs, this);
        channels = new AudioModel(this);
        // Como no AppController: o modelo manda ao motor o que o operador mudou.
        connect(channels, &AudioModel::volumeChanged, engine, &Engine::setAudioVolume);
        connect(channels, &AudioModel::muteChanged, engine, &Engine::setAudioMuted);
        lockedBus = -1;
        audioSettings = new AudioSettingsController(engine, this);
        audioSettings->setBusLock([this](int mix) { return mix == lockedBus ? QStringLiteral("no ar") : QString(); });
        routing = new AudioRouting(engine, channels, audioSettings, this);
        channels->setChannels(demo.audioChannels);
        routing->reset();
        functions = new ApiFunctions(targets());
        state = new ApiState(targets(), this);
    }

    void cleanup()
    {
        delete state;
        delete functions;
        delete routing;
        delete audioSettings;
        delete channels;
        delete media;
        delete output;
        delete recording;
        delete streaming;
        delete overlays;
        delete switcher;
        delete inputs;
        delete engine;
    }

    void setVolumeByNameOrNumber()
    {
        QVERIFY(run(QStringLiteral("SetVolume"), QStringLiteral("mic púlpito"), QStringLiteral("50")).ok);
        QVERIFY(qAbs(channel(PulpitRow).volumeDb + 6.0) < 0.1);
        QVERIFY(run(QStringLiteral("SetVolume"), QStringLiteral("4"), QStringLiteral("100")).ok);
        QCOMPARE(channel(BandRow).volumeDb, 0.0);
        QCOMPARE(engine->volumeCalls.last(), (QPair<int, double>{BandRow, 0.0}));
    }

    void setVolumeRejectsBadValues_data()
    {
        QTest::addColumn<QString>("input");
        QTest::addColumn<QString>("value");
        QTest::newRow("acima de 100") << QStringLiteral("2") << QStringLiteral("101");
        QTest::newRow("negativo") << QStringLiteral("2") << QStringLiteral("-1");
        QTest::newRow("texto") << QStringLiteral("2") << QStringLiteral("alto");
        QTest::newRow("sem value") << QStringLiteral("2") << QString();
        QTest::newRow("canal inexistente") << QStringLiteral("Violão") << QStringLiteral("50");
        QTest::newRow("número fora") << QStringLiteral("9") << QStringLiteral("50");
        QTest::newRow("sem input") << QString() << QStringLiteral("50");
    }

    void setVolumeRejectsBadValues()
    {
        QFETCH(QString, input);
        QFETCH(QString, value);
        const double before = channel(PulpitRow).volumeDb;
        ApiParams params;
        if (!input.isNull())
            params.insert(QStringLiteral("input"), input);
        if (!value.isNull())
            params.insert(QStringLiteral("value"), value);
        const ApiResult result = run(QStringLiteral("SetVolume"), params);
        QVERIFY(!result.ok);
        QVERIFY(!result.error.isEmpty());
        QCOMPARE(channel(PulpitRow).volumeDb, before);
    }

    void audioTogglesAndForcesMute()
    {
        QVERIFY(run(QStringLiteral("AudioOff"), QStringLiteral("2")).ok);
        QVERIFY(channel(PulpitRow).muted);
        QVERIFY(run(QStringLiteral("AudioOff"), QStringLiteral("2")).ok); // já mudo: fica
        QVERIFY(channel(PulpitRow).muted);
        QVERIFY(run(QStringLiteral("Audio"), QStringLiteral("2")).ok);
        QVERIFY(!channel(PulpitRow).muted);
        QVERIFY(run(QStringLiteral("AudioOn"), QStringLiteral("2")).ok);
        QVERIFY(!channel(PulpitRow).muted);
        QCOMPARE(engine->muteCalls.size(), 2); // só quando mudou
    }

    void masterVolumeAndMute()
    {
        QVERIFY(run(QStringLiteral("SetMasterVolume"), {{QStringLiteral("value"), QStringLiteral("100")}}).ok);
        QCOMPARE(channel(MasterRow).volumeDb, 0.0);
        QVERIFY(run(QStringLiteral("MasterAudioOff")).ok);
        QVERIFY(channel(MasterRow).muted);
        QVERIFY(run(QStringLiteral("MasterAudio")).ok);
        QVERIFY(!channel(MasterRow).muted);
    }

    void audioBusNeedsActiveBus()
    {
        const ApiResult refused = run(QStringLiteral("AudioBusOn"), QStringLiteral("2"), QStringLiteral("C"));
        QVERIFY(!refused.ok);
        QVERIFY(refused.error.contains(QStringLiteral("C")));

        QVERIFY(run(QStringLiteral("BusCAudioOn")).ok);
        QVERIFY(audioSettings->settings().bus(3).active);
        QVERIFY(run(QStringLiteral("AudioBusOn"), QStringLiteral("2"), QStringLiteral("c")).ok);
        QVERIFY(channel(PulpitRow).mixes & AudioMixes::bit(3));
        QCOMPARE(engine->mixesCalls.last().first, PulpitRow);
        QVERIFY(engine->mixesCalls.last().second & AudioMixes::bit(3));

        QVERIFY(run(QStringLiteral("AudioBus"), QStringLiteral("2"), QStringLiteral("C")).ok); // alterna: sai
        QVERIFY(!(channel(PulpitRow).mixes & AudioMixes::bit(3)));
        QVERIFY(run(QStringLiteral("AudioBusOff"), QStringLiteral("2"), QStringLiteral("M")).ok); // só nos buses
        QCOMPARE(int(channel(PulpitRow).mixes), int(AudioMixes::bit(BusA)));
    }

    void audioBusRejectsUnknownBusAndMaster()
    {
        QVERIFY(!run(QStringLiteral("AudioBus"), QStringLiteral("2"), QStringLiteral("G")).ok);
        QVERIFY(!run(QStringLiteral("AudioBus"), QStringLiteral("2")).ok);
        QVERIFY(!run(QStringLiteral("AudioBusOn"), QStringLiteral("Master"), QStringLiteral("M")).ok);
    }

    void busAudioTogglesBus()
    {
        QVERIFY(run(QStringLiteral("BusAAudio")).ok);
        QVERIFY(audioSettings->settings().bus(BusA).active);
        QVERIFY(run(QStringLiteral("BusAAudio")).ok);
        QVERIFY(!audioSettings->settings().bus(BusA).active);
        QVERIFY(run(QStringLiteral("BusEAudioOff")).ok);
        QVERIFY(!audioSettings->settings().bus(5).active);
        QVERIFY(!functions->permissionOf(QStringLiteral("BusFAudio")).has_value()); // só A–E
    }

    // Bus que leva o som de uma saída no ar: a API recebe a recusa com o motivo, e o bus fica.
    void busOffRefusedWhileOnAir()
    {
        QVERIFY(run(QStringLiteral("BusAAudioOn")).ok);
        lockedBus = BusA;
        const ApiResult result = run(QStringLiteral("BusAAudioOff"));
        QVERIFY(!result.ok);
        QCOMPARE(result.error, QStringLiteral("no ar"));
        QVERIFY(!run(QStringLiteral("BusAAudio")).ok); // alternar também desligaria
        QVERIFY(audioSettings->settings().bus(BusA).active);
        QVERIFY(run(QStringLiteral("BusAAudioOn")).ok); // ligar de novo não muda nada
    }

    void everyAudioFunctionNeedsAudioPermission()
    {
        const QStringList names{QStringLiteral("SetVolume"), QStringLiteral("Audio"), QStringLiteral("AudioOn"),
                                QStringLiteral("AudioOff"), QStringLiteral("AudioBus"), QStringLiteral("AudioBusOn"),
                                QStringLiteral("AudioBusOff"), QStringLiteral("SetMasterVolume"),
                                QStringLiteral("MasterAudio"), QStringLiteral("MasterAudioOn"),
                                QStringLiteral("MasterAudioOff"), QStringLiteral("BusAAudio"),
                                QStringLiteral("BusEAudioOn"), QStringLiteral("BusCAudioOff")};
        for (const QString &name : names)
            QCOMPARE(functions->permissionOf(name), std::optional<ApiPermission>(ApiPermission::Audio));

        const ApiPermissions noAudio = allApiPermissions() & ~ApiPermissions(ApiPermission::Audio);
        const ApiResult result = functions->execute(
            QStringLiteral("AudioOff"), {{QStringLiteral("input"), QStringLiteral("2")}}, noAudio);
        QVERIFY(result.isForbidden());
        QVERIFY(!channel(PulpitRow).muted);
    }

    void withoutMixerThereAreNoAudioFunctions()
    {
        ApiFunctions bare({inputs, switcher, overlays, output, media});
        QVERIFY(!bare.permissionOf(QStringLiteral("SetVolume")).has_value());
        ApiState bareState({inputs, switcher, overlays, output, media});
        QVERIFY(!bareState.state().contains(QStringLiteral("audio")));
    }

    void stateShowsChannelsAndBuses()
    {
        channels->setVolume(PulpitRow, -6.0);
        const QJsonObject audio = state->state().value(QStringLiteral("audio")).toObject();
        const QJsonArray list = audio.value(QStringLiteral("channels")).toArray();
        QCOMPARE(list.size(), 4);
        const QJsonObject pulpit = list.at(PulpitRow).toObject();
        QCOMPARE(pulpit.value(QStringLiteral("number")).toInt(), 2);
        QCOMPARE(pulpit.value(QStringLiteral("name")).toString(), QStringLiteral("Mic Púlpito"));
        QCOMPARE(pulpit.value(QStringLiteral("volume")).toInt(), 50);
        QCOMPARE(pulpit.value(QStringLiteral("volumeDb")).toDouble(), -6.0);
        QCOMPARE(pulpit.value(QStringLiteral("buses")).toArray(), (QJsonArray{QStringLiteral("M"), QStringLiteral("A")}));
        QVERIFY(list.at(MasterRow).toObject().value(QStringLiteral("master")).toBool());
        const QJsonArray buses = audio.value(QStringLiteral("buses")).toArray();
        QCOMPARE(buses.size(), 5);
        QCOMPARE(buses.at(0).toObject().value(QStringLiteral("bus")).toString(), QStringLiteral("A"));
        QVERIFY(!buses.at(0).toObject().value(QStringLiteral("active")).toBool());
    }

    void audioEventOnlyWhenSomethingChanges()
    {
        QSignalSpy events(state, &ApiState::eventOccurred);
        channels->setLevels(PulpitRow, -12.0, -14.0); // medidor: não é evento
        channels->setLevels(PulpitRow, -10.0, -11.0);
        QCOMPARE(events.count(), 0);

        channels->setVolume(PulpitRow, -3.0);
        QCOMPARE(events.count(), 1);
        QCOMPARE(events.first().at(0).toString(), QStringLiteral("audio"));
        channels->setVolume(PulpitRow, -3.0); // igual
        QCOMPARE(events.count(), 1);

        audioSettings->setBusActive(BusA, true);
        QCOMPARE(events.count(), 2);
        audioSettings->update({{QStringLiteral("referenceDb"), -20}}); // não aparece na API
        QCOMPARE(events.count(), 2);
        QVERIFY(ApiState::eventNames().contains(QStringLiteral("audio")));
    }
};

QTEST_GUILESS_MAIN(TestApiAudio)
#include "tst_apiaudio.moc"

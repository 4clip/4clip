#include "CapturedAudio.h"
#include "ObsAudioFilters.h"
#include "ObsEngine.h"
#include "ObsMasterBus.h"
#include "ObsSourceRelease.h"
#include "StreamSource.h"

#include <QElapsedTimer>
#include <QHash>
#include <QStandardPaths>
#include <QTest>
#include <QUdpSocket>

#include <obs.hpp>

#include <atomic>
#include <functional>
#include <memory>

using namespace fourclip;
using fourclip::test::CapturedRings;
using fourclip::test::CaptureSink;
using fourclip::test::Listened;

// Mixagens da libobs tocando em "dispositivos" (raw audio callback → anel → porta falsa), com a
// libobs de verdade (só no build com FOURCLIP_WITH_LIBOBS). Um vídeo com som no program chega ao
// Master e não ao bus A: o som dos inputs vai só para o Master. Também o equalizador da aba Áudio
// e o "Solo nos fones". Pula se a libobs não iniciar.
class TestObsAudio : public QObject
{
    Q_OBJECT

private:
    static constexpr int ListenMs = 4000;
    static constexpr int DrainMs = 200;
    static constexpr int ShortListenMs = 1500;
    static constexpr float AudiblePeak = 0.01f;
    static constexpr float SilentPeak = 0.001f;

    CapturedRings rings;
    std::unique_ptr<ObsEngine> engine;

    // Vídeo azul de 2 s com uma faixa de som (tests/fixtures), repetindo.
    static Input videoWithSound()
    {
        Input input;
        input.id = 1;
        input.name = QStringLiteral("Vídeo");
        input.kind = InputKind::Video;
        input.settings.insert(QStringLiteral("file"), QStringLiteral(FOURCLIP_TEST_FIXTURES "/azul-com-som.mp4"));
        input.settings.insert(QStringLiteral("loop"), true);
        return input;
    }

    // O que cada dispositivo ouve daqui em diante (o anel ainda tem o som de antes do comando).
    QHash<QString, Listened> heardNow()
    {
        test::listen(rings, DrainMs);
        return test::listen(rings, ShortListenMs);
    }

    float masterPeak() { return heardNow().value(QStringLiteral("master")).peak; }

    static InputAudio equalizer(double db)
    {
        InputAudio audio;
        audio.equalizer = true;
        audio.eqLowDb = db;
        audio.eqMidDb = db;
        audio.eqHighDb = db;
        return audio;
    }

    // Input Stream (SRT) escutando numa porta livre do 127.0.0.1, com "Receber o áudio" ligado:
    // a fonte segura a porta, e o motor espera a libobs soltá-la (ObsSourceRelease) antes de abrir
    // a nova. Ninguém precisa mandar nada: basta a fonte existir.
    static Input listeningStream(InputId id)
    {
        QUdpSocket socket;
        socket.bind(QHostAddress::LocalHost, 0);
        StreamSource source;
        source.url = QStringLiteral("srt://127.0.0.1:%1").arg(socket.localPort());
        source.srtMode = StreamSource::SrtMode::Listener;
        source.receiveAudio = true;
        Input input;
        input.id = id;
        input.name = QStringLiteral("Stream");
        input.kind = InputKind::Stream;
        input.settings = source.toSettings();
        return input;
    }

    // Milissegundos que `step` levou.
    static qint64 timed(const std::function<void()> &step)
    {
        QElapsedTimer timer;
        timer.start();
        step();
        return timer.elapsed();
    }

    static int filterIndex(obs_source_t *source, const char *name)
    {
        OBSSourceAutoRelease filter = obs_source_get_filter_by_name(source, name);
        return filter ? obs_source_filter_get_index(source, filter) : -1;
    }

private slots:
    void initTestCase()
    {
        QStandardPaths::setTestModeEnabled(true);
        ObsEngine::Options options;
        options.audioSinks = [this] { return std::make_unique<CaptureSink>(rings); };
        QString error;
        engine = ObsEngine::create(&error, options);
        if (!engine)
            QSKIP(qPrintable(QStringLiteral("libobs não iniciou: %1").arg(error)));
        Project project;
        project.name = QStringLiteral("Teste de áudio");
        project.inputs = {videoWithSound()};
        project.program = 1;
        engine->loadProject(project);
        engine->setProgramSource(1);
    }

    void cleanupTestCase() { engine.reset(); }

    void runsAtChosenSampleRate() { QCOMPARE(engine->audioSampleRate(), DefaultAudioSampleRate); }

    void masterHasProgramSoundAndBusDoesNot()
    {
        engine->setAudioOutputs({{0, QStringLiteral("master")}, {1, QStringLiteral("bus-a")}});
        QCOMPARE(rings.byDevice.size(), 2);
        const QHash<QString, Listened> heard = test::listen(rings, ListenMs);

        const Listened master = heard.value(QStringLiteral("master"));
        const Listened busA = heard.value(QStringLiteral("bus-a"));
        qInfo() << "Master:" << master.frames << "quadros, pico" << master.peak << "| bus A:" << busA.frames
                << "quadros, pico" << busA.peak;
        QVERIFY2(master.frames > DefaultAudioSampleRate, "a mixagem 0 não chegou ao anel");
        QVERIFY2(master.peak > AudiblePeak, "o Master chegou mudo");
        QVERIFY2(busA.frames > DefaultAudioSampleRate, "a mixagem 1 não chegou ao anel");
        QCOMPARE(busA.peak, 0.0f); // nenhum canal roteado ao bus A; o vídeo vai só ao Master
    }

    // Mudo do input num vídeo no ar: o Master fica em silêncio, também com a fonte refeita
    // (updateInput, troca de preset), e o som volta sem o mudo. Falhava antes: o mudo do input não
    // chegava às fontes do motor.
    void mutedVideoIsSilentInMaster()
    {
        engine->setInputMuted(1, true);
        QVERIFY2(masterPeak() < SilentPeak, "o vídeo mudo chegou ao Master");

        Input muted = videoWithSound();
        muted.muted = true;
        engine->updateInput(muted);
        engine->setProgramSource(1);
        QVERIFY2(masterPeak() < SilentPeak, "o vídeo mudo refeito chegou ao Master");

        engine->setInputMuted(1, false);
        QVERIFY2(masterPeak() > AudiblePeak, "sem o mudo, o vídeo não voltou ao Master");
    }

    // Um dispositivo que volta reabre só a rota dele; a que recusou abrir aparece como calada.
    void reapplyTouchesOnlyGivenDeviceAndReportsSilent()
    {
        engine->setAudioOutputs({});
        rings.opens.clear();
        rings.refusing = QStringLiteral("recusa");
        engine->setAudioOutputs({{0, QStringLiteral("master")}, {1, QStringLiteral("recusa")}});
        QCOMPARE(engine->silentAudioOutputs(), (QList<AudioOutputRoute>{{1, QStringLiteral("recusa")}}));

        engine->reapplyAudioDevices({QStringLiteral("recusa")});
        QCOMPARE(rings.opens.value(QStringLiteral("master")), 1);
        QCOMPARE(rings.opens.value(QStringLiteral("recusa")), 2);

        rings.refusing.clear();
        engine->reapplyAudioDevices({QStringLiteral("recusa")});
        QVERIFY(engine->silentAudioOutputs().isEmpty());
        QCOMPARE(rings.opens.value(QStringLiteral("master")), 1);
        engine->setAudioOutputs({});
    }

    // As três bandas em -20 dB derrubam o Master (comparação relativa: não depende do tom do
    // arquivo); desligar o equalizador traz o som de volta.
    void equalizerCutsMasterLevel()
    {
        engine->setAudioOutputs({{0, QStringLiteral("master")}});
        const float original = masterPeak();
        QVERIFY2(original > AudiblePeak, "o Master chegou mudo antes do equalizador");

        engine->setInputAudio(1, equalizer(InputAudio::MinEqDb));
        const float cut = masterPeak();
        qInfo() << "Pico do Master:" << original << "| com o equalizador em -20 dB:" << cut;
        QVERIFY2(cut < original * 0.2f, "o equalizador não baixou o Master");

        engine->setInputAudio(1, InputAudio());
        QVERIFY2(masterPeak() > original * 0.5f, "desligado o equalizador, o som não voltou");
        engine->setAudioOutputs({});
    }

    // A libobs passa o som do último índice para o primeiro: gate, depois equalizador, depois
    // compressor, qualquer que seja a ordem em que o operador os ligou; aplicar de novo não duplica.
    void equalizerFiltersStayInOrderAndAreNotDuplicated()
    {
        OBSDataAutoRelease settings = obs_data_create();
        obs_data_set_string(settings, "local_file", FOURCLIP_TEST_FIXTURES "/azul-com-som.mp4");
        OBSSourceAutoRelease source = obs_source_create_private("ffmpeg_source", "filtros", settings);
        QVERIFY(source);
        InputAudio audio;
        audio.compressor = true;
        ObsAudioFilters::apply({source.Get()}, audio);
        audio.equalizer = true;
        ObsAudioFilters::apply({source.Get()}, audio);
        audio.noiseGate = true;
        ObsAudioFilters::apply({source.Get()}, audio);
        audio.eqMidDb = -6.0;
        ObsAudioFilters::apply({source.Get()}, audio);

        QCOMPARE(obs_source_filter_count(source), size_t(3));
        const int gate = filterIndex(source, "4clip · noise gate");
        const int eq = filterIndex(source, "4clip · equalizador");
        const int compressor = filterIndex(source, "4clip · compressor");
        QVERIFY2(gate > eq && eq > compressor, qPrintable(QStringLiteral("índices %1 %2 %3").arg(gate).arg(eq).arg(compressor)));
        OBSSourceAutoRelease eqFilter = obs_source_get_filter_by_name(source, "4clip · equalizador");
        OBSDataAutoRelease eqSettings = obs_source_get_settings(eqFilter);
        QCOMPARE(obs_data_get_double(eqSettings, "mid"), -6.0);
    }

    // Limiter no Master do 4clip: com +24 dB de ganho no input, os fones no Master (que ouvem o
    // Master do 4clip, como os encoders) não passam do teto. Falhava antes: não havia limiter, e o
    // Master chegava cortado só em 1,0.
    void masterLimiterHoldsCeiling()
    {
        engine->setAudioOutputs({{0, QStringLiteral("master")}});
        InputAudio loud;
        loud.gainDb = 24.0;
        engine->setInputAudio(1, loud);
        const float unlimited = masterPeak();

        AudioSettings settings;
        settings.limiter = true;
        settings.limiterCeilingDb = -6.0;
        engine->setAudioSettings(settings);
        const float limited = masterPeak();
        qInfo() << "Pico do Master com +24 dB:" << unlimited << "| com o limiter em -6 dBFS:" << limited;
        QVERIFY2(limited > AudiblePeak, "com o limiter o Master ficou mudo");
        QVERIFY2(limited <= 0.502f + 0.001f, "o limiter deixou passar do teto");

        engine->setAudioSettings(AudioSettings{});
        engine->setInputAudio(1, InputAudio());
        QVERIFY2(masterPeak() > AudiblePeak, "sem o limiter, o Master não voltou");
        engine->setAudioOutputs({});
    }

    // A ponte entrega um bloco por ciclo: em ~4 s, os quadros do Master do 4clip batem com o
    // relógio e nenhum bloco é inventado ou descartado depois do começo.
    void masterBusIsContinuous()
    {
        ObsMasterBus bus(engine->audioSampleRate());
        QVERIFY(bus.audio());
        std::atomic<std::uint64_t> frames{0};
        const auto count = [](void *param, std::size_t, audio_data *data) {
            if (data)
                static_cast<std::atomic<std::uint64_t> *>(param)->fetch_add(data->frames);
        };
        QVERIFY(audio_output_connect(bus.audio(), 0, nullptr, count, &frames));
        QTest::qWait(500); // começo: espera os blocos da folga
        const std::uint64_t underrunsBefore = bus.underruns();
        const std::uint64_t framesBefore = frames.load();
        QTest::qWait(ListenMs);
        const std::uint64_t heard = frames.load() - framesBefore;
        audio_output_disconnect(bus.audio(), 0, count, &frames);

        const double expected = double(engine->audioSampleRate()) * ListenMs / 1000.0;
        qInfo() << "Master do 4clip:" << heard << "quadros em" << ListenMs << "ms (esperado" << expected
                << ") | silêncio" << bus.underruns() << "| descartados" << bus.dropped();
        QVERIFY2(double(heard) > expected * 0.9 && double(heard) < expected * 1.1, "a ponte não segue o relógio");
        QCOMPARE(bus.underruns(), underrunsBefore);
        QCOMPARE(bus.dropped(), std::uint64_t(0));
    }

    // Pré-fader: o input mudo some do Master, mas os fones em solo o ouvem; sem solo, os fones
    // voltam à mixagem (muda).
    void soloHearsMutedInputPreFader()
    {
        const AudioOutputRoute phones{0, QStringLiteral("fones")};
        engine->setAudioOutputs({{0, QStringLiteral("master")}, phones});
        engine->setInputMuted(1, true);
        engine->setAudioSolo(phones, 1);
        QHash<QString, Listened> heard = heardNow();
        qInfo() << "Solo: fones" << heard.value(QStringLiteral("fones")).peak << "| Master"
                << heard.value(QStringLiteral("master")).peak;
        QVERIFY2(heard.value(QStringLiteral("fones")).peak > AudiblePeak, "o solo não chegou aos fones");
        QVERIFY2(heard.value(QStringLiteral("master")).peak < SilentPeak, "o input mudo chegou ao Master");

        engine->setAudioSolo(phones, NoInput);
        heard = heardNow();
        QVERIFY2(heard.value(QStringLiteral("fones")).peak < SilentPeak, "sem solo, os fones não voltaram à mixagem");
    }

    // Fontes refeitas (updateInput): o solo segue a fonte nova.
    void soloFollowsSourceAfterUpdateInput()
    {
        const AudioOutputRoute phones{0, QStringLiteral("fones")};
        engine->setAudioSolo(phones, 1);
        Input muted = videoWithSound();
        muted.muted = true;
        engine->updateInput(muted);
        engine->setProgramSource(1);
        const QHash<QString, Listened> heard = heardNow();
        QVERIFY2(heard.value(QStringLiteral("fones")).peak > AudiblePeak, "o solo parou com a fonte refeita");
        QVERIFY2(heard.value(QStringLiteral("master")).peak < SilentPeak, "o input mudo chegou ao Master");
    }

    // O solo segura a fonte do input (referência forte): em update, rebuild e remove ele a solta
    // antes da espera do ObsSourceRelease. Sem isso, cada chamada esperaria ReleaseTimeoutMs com
    // a porta (ou a câmera) antiga ainda presa. O Stream tem a espera e não precisa de dispositivo.
    void soloReleasesTheStreamBeforeWaitingForThePort()
    {
        constexpr InputId StreamId = 5;
        const AudioOutputRoute phones{0, QStringLiteral("fones")};
        engine->setAudioOutputs({{0, QStringLiteral("master")}, phones});
        const Input stream = listeningStream(StreamId);
        engine->addInput(stream);
        // Cada passo começa com o solo preso na fonte atual: um passo sem a guarda não esconde o
        // seguinte.
        const auto soloOnStream = [&] {
            engine->setAudioSolo(phones, NoInput);
            engine->setAudioSolo(phones, StreamId);
            QTest::qWait(300); // a fonte abre a porta
        };

        soloOnStream();
        const qint64 update = timed([&] { engine->updateInput(stream); });
        Project project;
        project.name = QStringLiteral("Teste de áudio");
        project.inputs = {videoWithSound(), stream};
        project.program = 1;
        soloOnStream();
        const qint64 reload = timed([&] { engine->loadProject(project); });
        engine->setProgramSource(1);
        soloOnStream();
        const qint64 remove = timed([&] { engine->removeInput(StreamId); });
        qInfo() << "Solo no stream: update" << update << "ms | loadProject" << reload << "ms | remove" << remove
                << "ms";
        QVERIFY2(update < ObsSourceRelease::ReleaseTimeoutMs, "updateInput esperou a referência do solo");
        QVERIFY2(reload < ObsSourceRelease::ReleaseTimeoutMs, "loadProject esperou a referência do solo");
        QVERIFY2(remove < ObsSourceRelease::ReleaseTimeoutMs, "removeInput esperou a referência do solo");

        engine->setAudioSolo(phones, NoInput);
        engine->setInputMuted(1, false);
    }

    void removingRoutesStopsCapture()
    {
        engine->setAudioOutputs({{0, QStringLiteral("master")}});
        QCOMPARE(rings.byDevice.size(), 1);
        engine->setAudioOutputs({});
        QVERIFY(rings.byDevice.isEmpty());
        QTest::qWait(200); // a libobs não escreve mais em anel solto (sem travar ou estourar)
    }

    // Por último: remove o input do teste. A captura do solo sai antes da fonte, sem travar.
    void removingSoloInputDoesNotCrash()
    {
        const AudioOutputRoute phones{0, QStringLiteral("fones")};
        engine->setAudioOutputs({{0, QStringLiteral("master")}, phones});
        engine->setAudioSolo(phones, 1);
        QVERIFY2(heardNow().value(QStringLiteral("fones")).peak > AudiblePeak, "o solo não chegou aos fones");

        engine->setProgramSource(NoInput); // quem remove tira do ar antes (InputsController)
        engine->removeInput(1);
        QTest::qWait(200);
        QVERIFY2(heardNow().value(QStringLiteral("fones")).peak < SilentPeak, "o input removido continuou no solo");
        engine->setAudioSolo(phones, NoInput);
        engine->setAudioOutputs({});
    }
};

QTEST_MAIN(TestObsAudio)
#include "tst_obsaudio.moc"

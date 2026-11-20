#include "CapturedAudio.h"
#include "ObsEngine.h"

#include <QHash>
#include <QStandardPaths>
#include <QTest>

#include <memory>

using namespace take;
using take::test::CapturedRings;
using take::test::CaptureSink;
using take::test::Listened;

// Mixagens da libobs tocando em "dispositivos" (raw audio callback → anel → porta falsa), com a
// libobs de verdade (só no build com TAKE_WITH_LIBOBS). Um vídeo com som no program chega ao
// Master e não ao bus A: o som dos inputs vai só para o Master. Pula se a libobs não iniciar.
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
        input.settings.insert(QStringLiteral("file"), QStringLiteral(TAKE_TEST_FIXTURES "/azul-com-som.mp4"));
        input.settings.insert(QStringLiteral("loop"), true);
        return input;
    }

    // O pico do Master daqui em diante (o anel ainda tem o som de antes do comando).
    float masterPeak()
    {
        test::listen(rings, DrainMs);
        return test::listen(rings, ShortListenMs).value(QStringLiteral("master")).peak;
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

    void removingRoutesStopsCapture()
    {
        engine->setAudioOutputs({{0, QStringLiteral("master")}});
        QCOMPARE(rings.byDevice.size(), 1);
        engine->setAudioOutputs({});
        QVERIFY(rings.byDevice.isEmpty());
        QTest::qWait(200); // a libobs não escreve mais em anel solto (sem travar ou estourar)
    }
};

QTEST_MAIN(TestObsAudio)
#include "tst_obsaudio.moc"

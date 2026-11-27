#include "CapturedAudio.h"
#include "ObsEngine.h"

#include <QStandardPaths>
#include <QTest>

#include <memory>

using namespace fourclip;
using fourclip::test::CapturedRings;
using fourclip::test::CaptureSink;

// "Sempre ligado" com a libobs de verdade (ObsAlwaysOnAudio): o som de um vídeo fora do program
// chega ao Master pelo ▶; nada toca sozinho ao abrir o preset; no program e "Sempre ligado" ao
// mesmo tempo não soma duas vezes; o mudo cala; "Segue o vídeo" fora do ar não sai; e nunca vai
// aos buses. O Master é ouvido por uma porta de teste (nada sai nos alto-falantes).
class TestObsAlwaysOn : public QObject
{
    Q_OBJECT

private:
    static constexpr InputId MusicId = 1;
    static constexpr InputId TitleId = 2;
    static constexpr int DrainMs = 300;
    static constexpr int ListenMs = 700;
    static constexpr float AudiblePeak = 0.01f;
    static constexpr float SilentPeak = 0.001f;
    static constexpr float DoubledRatio = 1.6f; // somado duas vezes, o pico quase dobra

    std::unique_ptr<ObsEngine> engine;
    CapturedRings rings;

    static InputAudio audio(InputAudio::Mode mode)
    {
        InputAudio result;
        result.mode = mode;
        return result;
    }

    static Input musicInput()
    {
        Input input;
        input.id = MusicId;
        input.name = QStringLiteral("Hino");
        input.kind = InputKind::Video;
        input.settings.insert(QStringLiteral("file"), QStringLiteral(FOURCLIP_TEST_FIXTURES "/azul-com-som.mp4"));
        input.settings.insert(QStringLiteral("loop"), true); // som contínuo para medir
        input.audio = audio(InputAudio::Mode::AlwaysOn);
        return input;
    }

    static Input titleInput()
    {
        Input input;
        input.id = TitleId;
        input.name = QStringLiteral("Título");
        input.kind = InputKind::Title;
        return input;
    }

    QHash<QString, test::Listened> listenFromNow()
    {
        test::listen(rings, DrainMs);
        return test::listen(rings, ListenMs);
    }

    float masterPeak() { return listenFromNow().value(QStringLiteral("master")).peak; }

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
        QVERIFY(engine->supportsAlwaysOnInputAudio());
        Project project;
        project.name = QStringLiteral("Sempre ligado");
        project.inputs = {musicInput(), titleInput()};
        engine->loadProject(project);
        engine->setProgramSource(TitleId);
        engine->setAudioOutputs({{AudioMixes::Master, QStringLiteral("master")}, {1, QStringLiteral("bus-a")}});
    }

    // Abrir o preset não toca a música: só o ▶.
    void nothingPlaysWhenThePresetOpens()
    {
        QTest::qWait(1000);
        const float peak = masterPeak();
        qInfo() << "Ao abrir, Master: pico" << peak;
        QVERIFY2(peak < SilentPeak, qPrintable(QStringLiteral("tocou sozinho: pico %1").arg(peak)));
    }

    void playOffProgramReachesMasterOnly()
    {
        engine->mediaCommand(MusicId, MediaCommand::PlayPause);
        QTest::qWait(500);
        const QHash<QString, test::Listened> heard = listenFromNow();
        const float master = heard.value(QStringLiteral("master")).peak;
        const float busA = heard.value(QStringLiteral("bus-a")).peak;
        qInfo() << "Sempre ligado fora do program: Master" << master << "| bus A" << busA;
        QVERIFY2(master > AudiblePeak, qPrintable(QStringLiteral("Master com pico %1").arg(master)));
        QCOMPARE(busA, 0.0f);
    }

    void inProgramIsNotCountedTwice()
    {
        const float offProgram = masterPeak();
        engine->setProgramSource(MusicId);
        QTest::qWait(300);
        const float inProgram = masterPeak();
        qInfo() << "Fora do program:" << offProgram << "| no program também:" << inProgram;
        QVERIFY(inProgram > AudiblePeak);
        QVERIFY2(inProgram < offProgram * DoubledRatio,
                 qPrintable(QStringLiteral("somou duas vezes: %1 → %2").arg(offProgram).arg(inProgram)));
        engine->setProgramSource(TitleId);
    }

    void muteSilencesIt()
    {
        engine->setInputMuted(MusicId, true);
        const float muted = masterPeak();
        engine->setInputMuted(MusicId, false);
        qInfo() << "Mudo:" << muted;
        QVERIFY2(muted < SilentPeak, qPrintable(QStringLiteral("mudo com pico %1").arg(muted)));
    }

    // De volta a "Segue o vídeo" fora do ar: o som não sai (a mídia para, como um vídeo que sai do
    // ar). "Sempre ligado" de novo só soa pelo ▶.
    void followVideoOffAirIsSilent()
    {
        engine->setInputAudio(MusicId, audio(InputAudio::Mode::FollowVideo));
        const float silent = masterPeak();
        qInfo() << "Segue o vídeo fora do ar:" << silent;
        QVERIFY2(silent < SilentPeak, qPrintable(QStringLiteral("vazou: pico %1").arg(silent)));
        engine->setInputAudio(MusicId, audio(InputAudio::Mode::AlwaysOn));
        QVERIFY(masterPeak() < SilentPeak); // não volta a tocar sozinho
        engine->mediaCommand(MusicId, MediaCommand::PlayPause);
        QTest::qWait(500);
        QVERIFY(masterPeak() > AudiblePeak);
    }

    // Refazer as fontes do input (propriedades) mantém o "Sempre ligado" (a fonte nova começa
    // parada: o ▶ toca).
    void rebuiltInputStaysAlwaysOn()
    {
        engine->updateInput(musicInput());
        QTest::qWait(500);
        QVERIFY(masterPeak() < SilentPeak);
        engine->mediaCommand(MusicId, MediaCommand::PlayPause);
        QTest::qWait(500);
        const float peak = masterPeak();
        qInfo() << "Depois de refazer a fonte:" << peak;
        QVERIFY2(peak > AudiblePeak, qPrintable(QStringLiteral("Master com pico %1").arg(peak)));
    }

    void cleanupTestCase()
    {
        if (engine)
            engine->setAudioOutputs({});
        engine.reset();
    }
};

QTEST_MAIN(TestObsAlwaysOn)
#include "tst_obsalwayson.moc"

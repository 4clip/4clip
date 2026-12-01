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
// aos buses. Vídeo e lista no padrão do tipo: o ▶ fora do ar soa; cortar para um vídeo parado o
// toca; o que já tocava segue de onde está, sem somar duas vezes. O Master é ouvido por uma porta
// de teste (nada sai nos alto-falantes).
class TestObsAlwaysOn : public QObject
{
    Q_OBJECT

private:
    static constexpr InputId MusicId = 1;
    static constexpr InputId TitleId = 2;
    static constexpr InputId ClipId = 3; // vídeo curto (2 s), sem repetir, no padrão do tipo
    static constexpr InputId ListId = 4; // lista com o mesmo vídeo, no padrão do tipo
    static constexpr int DrainMs = 300;
    static constexpr int ListenMs = 700;
    static constexpr float AudiblePeak = 0.01f;
    static constexpr float SilentPeak = 0.001f;
    static constexpr float DoubledRatio = 1.6f; // somado duas vezes, o pico quase dobra
    static constexpr int ClipHeadMs = 800;      // tocado pelo ▶ antes do corte
    static constexpr int RestartedMs = 600;     // posição logo depois do corte se tivesse recomeçado

    std::unique_ptr<ObsEngine> engine;
    CapturedRings rings;
    QHash<int, std::pair<int, MediaState>> media; // último estado de cada input: posição, estado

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

    static Input clipInput()
    {
        Input input;
        input.id = ClipId;
        input.name = QStringLiteral("Vinheta");
        input.kind = InputKind::Video;
        input.settings.insert(QStringLiteral("file"), QStringLiteral(FOURCLIP_TEST_FIXTURES "/azul-com-som.mp4"));
        input.audio.mode = InputAudio::defaultModeFor(input.kind);
        return input;
    }

    static Input listInput()
    {
        Input input;
        input.id = ListId;
        input.name = QStringLiteral("Avisos");
        input.kind = InputKind::List;
        const QVariantMap item{{QStringLiteral("file"), QStringLiteral(FOURCLIP_TEST_FIXTURES "/azul-com-som.mp4")}};
        input.settings.insert(QStringLiteral("items"), QVariantList{item});
        input.audio.mode = InputAudio::defaultModeFor(input.kind);
        return input;
    }

    MediaState stateOf(InputId input) const { return media.value(input).second; }
    int positionOf(InputId input) const { return media.value(input).first; }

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
        connect(engine.get(), &Engine::mediaStatusChanged, this, [this](int input, int positionMs, int, int state) {
            media.insert(input, {positionMs, MediaState(state)});
        });
        Project project;
        project.name = QStringLiteral("Sempre ligado");
        project.inputs = {musicInput(), titleInput(), clipInput(), listInput()};
        engine->loadProject(project);
        engine->setProgramSource(TitleId);
        engine->setAudioOutputs({{AudioMixes::Master, QStringLiteral("master")}, {1, QStringLiteral("bus-a")}});
    }

    // Abrir o preset não toca a música: só o ▶.
    void nothingPlaysWhenThePresetOpens()
    {
        QTest::qWait(1000);
        const float peak = masterPeak();
        qInfo() << "Ao abrir, Master: pico" << peak << "| estados: música" << int(stateOf(MusicId)) << "vinheta"
                << int(stateOf(ClipId)) << "lista" << int(stateOf(ListId));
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

    // --- Vídeo e lista no padrão do tipo: o ▶ fora do ar toca; o corte toca como sempre ---

    void videoPlayOffAirSoundsOnMaster()
    {
        engine->mediaCommand(MusicId, MediaCommand::Stop); // só a vinheta soa daqui em diante
        QVERIFY(masterPeak() < SilentPeak);
        engine->mediaCommand(ClipId, MediaCommand::PlayPause);
        QTest::qWait(200);
        const float peak = masterPeak();
        qInfo() << "Vinheta pelo ▶ fora do ar:" << peak;
        QVERIFY2(peak > AudiblePeak, qPrintable(QStringLiteral("Master com pico %1").arg(peak)));
        QTRY_COMPARE_WITH_TIMEOUT(stateOf(ClipId), MediaState::Ended, 3000);
    }

    // Parada (aqui, no fim): cortar para ela toca do início, como sempre; sair do ar pausa.
    void cuttingToAStoppedVideoPlaysIt()
    {
        engine->setProgramSource(ClipId);
        QTRY_COMPARE_WITH_TIMEOUT(stateOf(ClipId), MediaState::Playing, 2000);
        const float peak = masterPeak();
        qInfo() << "Vinheta parada cortada para o program:" << peak;
        QVERIFY2(peak > AudiblePeak, qPrintable(QStringLiteral("Master com pico %1").arg(peak)));
        engine->setProgramSource(TitleId);
        QTRY_COMPARE_WITH_TIMEOUT(stateOf(ClipId), MediaState::Paused, 2000);
        QVERIFY(masterPeak() < SilentPeak);
    }

    // Tocando pelo ▶ fora do ar: o corte não recomeça, segue de onde está.
    void playingVideoKeepsGoingWhenCut()
    {
        engine->mediaCommand(ClipId, MediaCommand::PlayPause);
        QTest::qWait(ClipHeadMs);
        engine->setProgramSource(ClipId);
        QTest::qWait(300);
        qInfo() << "Posição depois do corte:" << positionOf(ClipId);
        QCOMPARE(stateOf(ClipId), MediaState::Playing);
        QVERIFY2(positionOf(ClipId) > RestartedMs,
                 qPrintable(QStringLiteral("recomeçou: posição %1 ms").arg(positionOf(ClipId))));
        engine->setProgramSource(TitleId);
        QTRY_COMPARE_WITH_TIMEOUT(stateOf(ClipId), MediaState::Paused, 2000);
    }

    void videoOnAirIsNotCountedTwice()
    {
        engine->setMediaLooping(ClipId, true); // som contínuo para comparar
        engine->mediaCommand(ClipId, MediaCommand::PlayPause);
        QTest::qWait(300);
        const float offProgram = masterPeak();
        engine->setProgramSource(ClipId);
        QTest::qWait(300);
        const float inProgram = masterPeak();
        qInfo() << "Vinheta fora do program:" << offProgram << "| no program:" << inProgram;
        QVERIFY(offProgram > AudiblePeak);
        QVERIFY(inProgram > AudiblePeak);
        QVERIFY2(inProgram < offProgram * DoubledRatio,
                 qPrintable(QStringLiteral("somou duas vezes: %1 → %2").arg(offProgram).arg(inProgram)));
        engine->setProgramSource(TitleId);
        QTRY_COMPARE_WITH_TIMEOUT(stateOf(ClipId), MediaState::Paused, 2000);
        engine->setMediaLooping(ClipId, false);
    }

    // Saiu do ar no meio: volta de onde parou, não do começo. A igreja passa o vídeo até um ponto
    // e continua depois; o botão de reiniciar é que recomeça.
    void videoResumesWhereItLeftOff()
    {
        engine->mediaCommand(ClipId, MediaCommand::Stop);
        QTRY_COMPARE_WITH_TIMEOUT(stateOf(ClipId), MediaState::Stopped, 2000);
        engine->setProgramSource(ClipId);
        QTRY_COMPARE_WITH_TIMEOUT(stateOf(ClipId), MediaState::Playing, 2000);
        QTest::qWait(ClipHeadMs);
        engine->setProgramSource(TitleId);
        QTRY_COMPARE_WITH_TIMEOUT(stateOf(ClipId), MediaState::Paused, 2000);
        const int leftAt = positionOf(ClipId);
        qInfo() << "Saiu do ar em" << leftAt << "ms";
        QVERIFY(leftAt > RestartedMs);

        engine->setProgramSource(ClipId);
        QTRY_COMPARE_WITH_TIMEOUT(stateOf(ClipId), MediaState::Playing, 2000);
        QTest::qWait(200);
        QVERIFY2(positionOf(ClipId) >= leftAt,
                 qPrintable(QStringLiteral("recomeçou: saiu em %1 ms, voltou em %2 ms").arg(leftAt).arg(positionOf(ClipId))));

        engine->mediaCommand(ClipId, MediaCommand::Restart);
        QTRY_VERIFY_WITH_TIMEOUT(positionOf(ClipId) < leftAt, 2000);
        engine->setProgramSource(TitleId);
        QTRY_COMPARE_WITH_TIMEOUT(stateOf(ClipId), MediaState::Paused, 2000);
    }

    // A lista não tocou ao abrir (nothingPlaysWhenThePresetOpens) e toca ao entrar no ar.
    void cuttingToAListPlaysIt()
    {
        engine->setProgramSource(ListId);
        QTRY_COMPARE_WITH_TIMEOUT(stateOf(ListId), MediaState::Playing, 2000);
        const float peak = masterPeak();
        qInfo() << "Lista cortada para o program:" << peak;
        QVERIFY2(peak > AudiblePeak, qPrintable(QStringLiteral("Master com pico %1").arg(peak)));
        engine->setProgramSource(TitleId);
        QTest::qWait(300);
        QVERIFY(masterPeak() < SilentPeak);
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

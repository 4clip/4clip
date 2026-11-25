#include "AudioRing.h"
#include "AudioSinkPort.h"
#include "ObsEngine.h"
#include "ObsStinger.h"

#include <QElapsedTimer>
#include <QFile>
#include <QHash>
#include <QImage>
#include <QProcess>
#include <QSignalSpy>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QTest>

#include <algorithm>
#include <cmath>
#include <functional>
#include <memory>
#include <vector>

using namespace fourclip;

namespace {

// "Dispositivo" de teste: guarda o anel que a placa leria (nada toca nos alto-falantes).
class CaptureSink final : public AudioSinkPort
{
public:
    explicit CaptureSink(QHash<QString, AudioRing *> &rings)
        : m_rings(rings)
    {
    }
    ~CaptureSink() override { close(); }

    bool open(const QString &deviceId, AudioRing *ring, int) override
    {
        m_device = deviceId;
        m_rings.insert(deviceId, ring);
        return true;
    }
    void close() override
    {
        m_rings.remove(m_device);
        m_device.clear();
    }
    bool isOpen() const override { return !m_device.isEmpty(); }

private:
    QHash<QString, AudioRing *> &m_rings;
    QString m_device;
};

bool isRed(QColor color)
{
    return color.red() > 150 && color.blue() < 90;
}

bool isBlue(QColor color)
{
    return color.blue() > 150 && color.red() < 90;
}

bool isGreen(QColor color)
{
    return color.green() > 150 && color.red() < 90 && color.blue() < 90;
}

} // namespace

// Transições com a libobs de verdade (só no build com FOURCLIP_WITH_LIBOBS; .app com a libobs
// dentro, como o tst_obscaptures): direção do Wipe e Merge pela T-bar; Stinger com um vídeo com
// alfa feito pelo ffmpeg no teste (o program troca no ponto de corte, a duração vem do vídeo e o
// som vai só ao Master); stinger sem arquivo cai para Fade com o sinal. Pula se a libobs não
// iniciar; os casos de stinger pulam sem ffmpeg.
class TestObsTransitions : public QObject
{
    Q_OBJECT

private:
    static constexpr InputId Red = 1;
    static constexpr InputId Blue = 2;
    static constexpr int FrameTimeoutMs = 5000;
    static constexpr int TransitionTimeoutMs = 8000;

    QTemporaryDir dir;
    QString ffmpeg;
    QHash<QString, AudioRing *> rings;
    std::unique_ptr<ObsEngine> engine;
    QImage lastProgram;

    QString picture(const QString &name, QColor color) const
    {
        QImage image(320, 180, QImage::Format_RGB32);
        image.fill(color);
        const QString path = dir.filePath(name);
        image.save(path);
        return path;
    }

    static Input imageInput(InputId id, const QString &file)
    {
        Input input;
        input.id = id;
        input.name = QStringLiteral("Imagem %1").arg(id);
        input.kind = InputKind::Image;
        input.settings.insert(QStringLiteral("file"), file);
        input.settings.insert(QStringLiteral("fit"), QStringLiteral("fill"));
        return input;
    }

    // Vídeo de 1 s, transparente, com um quadrado verde no canto de cima à esquerda (ProRes 4444
    // com alfa, o .mov de stinger mais comum) e, se pedido, um tom de 440 Hz.
    QString stingerVideo(const QString &name, bool withSound) const
    {
        const QString path = dir.filePath(name);
        QStringList args{QStringLiteral("-v"), QStringLiteral("error"), QStringLiteral("-y"), QStringLiteral("-f"),
                         QStringLiteral("lavfi"), QStringLiteral("-i"),
                         // drawbox não mexe no alfa: o quadrado opaco entra por overlay.
                         QStringLiteral("color=c=black@0.0:s=320x180:r=30:d=1,format=rgba[fundo];"
                                        "color=c=lime:s=80x45:r=30:d=1,format=rgba[quadrado];"
                                        "[fundo][quadrado]overlay=0:0:format=auto")};
        if (withSound)
            args << QStringLiteral("-f") << QStringLiteral("lavfi") << QStringLiteral("-i")
                 << QStringLiteral("sine=frequency=440:sample_rate=48000:duration=1") << QStringLiteral("-c:a")
                 << QStringLiteral("pcm_s16le") << QStringLiteral("-shortest");
        args << QStringLiteral("-c:v") << QStringLiteral("prores_ks") << QStringLiteral("-profile:v")
             << QStringLiteral("4444") << QStringLiteral("-pix_fmt") << QStringLiteral("yuva444p10le") << path;
        return runFfmpeg(args) ? path : QString();
    }

    QString toneTrack(const QString &name) const
    {
        const QString path = dir.filePath(name);
        const QStringList args{QStringLiteral("-v"),     QStringLiteral("error"),
                               QStringLiteral("-y"),     QStringLiteral("-f"),
                               QStringLiteral("lavfi"),  QStringLiteral("-i"),
                               QStringLiteral("sine=frequency=660:sample_rate=48000:duration=2"),
                               QStringLiteral("-c:a"),   QStringLiteral("pcm_s16le"),
                               path};
        return runFfmpeg(args) ? path : QString();
    }

    // Trilha com imagem: vídeo verde de tela cheia com som (como a capa de um MP3 ou M4A).
    QString greenTrack(const QString &name) const
    {
        const QString path = dir.filePath(name);
        const QStringList args{
            QStringLiteral("-v"),     QStringLiteral("error"),   QStringLiteral("-y"),
            QStringLiteral("-f"),     QStringLiteral("lavfi"),   QStringLiteral("-i"),
            QStringLiteral("color=c=lime:s=1920x1080:r=30:d=2"),
            QStringLiteral("-f"),     QStringLiteral("lavfi"),   QStringLiteral("-i"),
            QStringLiteral("sine=frequency=660:sample_rate=48000:duration=2"),
            QStringLiteral("-c:v"),   QStringLiteral("mpeg4"),   QStringLiteral("-c:a"),
            QStringLiteral("aac"),    QStringLiteral("-shortest"), path};
        return runFfmpeg(args) ? path : QString();
    }

    bool runFfmpeg(const QStringList &args) const
    {
        QProcess process;
        process.start(ffmpeg, args);
        return process.waitForFinished(30000) && process.exitCode() == 0;
    }

    void requireFfmpeg()
    {
        if (ffmpeg.isEmpty())
            QSKIP("ffmpeg não encontrado: sem vídeo de stinger para testar");
    }

    // Red no ar, Blue no preview.
    void resetToRed()
    {
        engine->setPreviewSource(Blue);
        engine->setProgramSource(Red);
        QVERIFY(waitForProgram([](const QImage &image) { return isRed(center(image)); }));
    }

    static QColor at(const QImage &image, double x, double y)
    {
        return image.pixelColor(int(x * (image.width() - 1)), int(y * (image.height() - 1)));
    }
    static QColor center(const QImage &image) { return at(image, 0.5, 0.5); }

    bool waitForProgram(const std::function<bool(const QImage &)> &wanted, int timeoutMs = FrameTimeoutMs)
    {
        QElapsedTimer clock;
        clock.start();
        while (clock.elapsed() < timeoutMs) {
            QTest::qWait(30);
            if (!lastProgram.isNull() && wanted(lastProgram))
                return true;
        }
        return false;
    }

    struct StingerRun
    {
        qint64 firstBlueMs = -1;
        qint64 finishedMs = -1;
        bool sawGreenCorner = false;
        bool sawGreenCenter = false;
        qint64 fallbackMs = -1;
        int fallbacks = 0;
    };

    // Dispara e acompanha o program até o fim (tempos desde o disparo).
    StingerRun runAutomatic(const TransitionSpec &spec)
    {
        StingerRun run;
        QSignalSpy fallbacks(engine.get(), &Engine::transitionFallback);
        QSignalSpy finished(engine.get(), &Engine::transitionFinished);
        QElapsedTimer clock;
        clock.start();
        engine->startTransition(spec);
        while (finished.isEmpty() && clock.elapsed() < TransitionTimeoutMs) {
            QTest::qWait(10);
            if (lastProgram.isNull())
                continue;
            if (run.fallbackMs < 0 && !fallbacks.isEmpty())
                run.fallbackMs = clock.elapsed();
            run.sawGreenCorner = run.sawGreenCorner || isGreen(at(lastProgram, 0.05, 0.05));
            run.sawGreenCenter = run.sawGreenCenter || isGreen(center(lastProgram));
            if (run.firstBlueMs < 0 && isBlue(center(lastProgram)))
                run.firstBlueMs = clock.elapsed();
        }
        run.finishedMs = finished.isEmpty() ? -1 : clock.elapsed();
        run.fallbacks = int(fallbacks.size());
        engine->setProgramSource(Blue); // o que o SwitcherController faz no fim
        return run;
    }

    // Dispara `spec` com Red no ar e diz se a transição começou na hora (sem esperar o vídeo
    // abrir); espera o fim antes de voltar.
    bool startsAtOnce(const TransitionSpec &spec)
    {
        resetToRed();
        QSignalSpy progress(engine.get(), &Engine::transitionProgress);
        QSignalSpy finished(engine.get(), &Engine::transitionFinished);
        engine->startTransition(spec);
        const bool atOnce = !progress.isEmpty();
        finished.wait(TransitionTimeoutMs);
        engine->setProgramSource(Blue);
        return atOnce;
    }

    static TransitionSpec stinger(const QString &video, CutPointUnit unit, int cutPoint)
    {
        TransitionSpec spec = TransitionSpec::of(TransitionKind::Stinger, 300); // vale só no Fade
        spec.stinger.videoPath = video;
        spec.stinger.cutPointUnit = unit;
        spec.stinger.cutPoint = cutPoint;
        return spec;
    }

    // Maior pico de cada "dispositivo" durante `ms`.
    QHash<QString, float> listenWhile(const std::function<void()> &action, int ms)
    {
        QHash<QString, float> peaks;
        std::vector<float> buffer(2048 * AudioRing::Channels);
        for (AudioRing *ring : std::as_const(rings)) // descarta o que chegou antes
            while (ring->read(buffer.data(), 2048) > 0) {}
        action();
        QElapsedTimer clock;
        clock.start();
        while (clock.elapsed() < ms) {
            QTest::qWait(20);
            for (auto it = rings.cbegin(); it != rings.cend(); ++it) {
                int read = 0;
                while ((read = it.value()->read(buffer.data(), 2048)) > 0)
                    for (int i = 0; i < read * AudioRing::Channels; ++i)
                        peaks[it.key()] = std::max(peaks.value(it.key()), std::fabs(buffer[std::size_t(i)]));
            }
        }
        return peaks;
    }

private slots:
    void initTestCase()
    {
        QStandardPaths::setTestModeEnabled(true);
        QVERIFY(dir.isValid());
        ffmpeg = QStandardPaths::findExecutable(QStringLiteral("ffmpeg"));
        if (ffmpeg.isEmpty())
            ffmpeg = QStandardPaths::findExecutable(
                QStringLiteral("ffmpeg"), {QStringLiteral("/opt/homebrew/bin"), QStringLiteral("/usr/local/bin")});
        ObsEngine::Options options;
        options.audioSinks = [this] { return std::make_unique<CaptureSink>(rings); };
        QString error;
        engine = ObsEngine::create(&error, options);
        if (!engine)
            QSKIP(qPrintable(QStringLiteral("libobs não iniciou: %1").arg(error)));
        connect(engine.get(), &Engine::thumbnailReady, this, [this](int key, const QImage &image) {
            if (key == ProgramThumbnailKey && !image.isNull())
                lastProgram = image;
        });
        Project project;
        project.name = QStringLiteral("Transições");
        project.inputs = {imageInput(Red, picture(QStringLiteral("vermelho.png"), QColor(220, 30, 30))),
                          imageInput(Blue, picture(QStringLiteral("azul.png"), QColor(30, 60, 220)))};
        project.program = Red;
        engine->loadProject(project);
        engine->setThumbnailKeys({ProgramThumbnailKey});
    }

    void cleanupTestCase() { engine.reset(); }

    void wipeEntersFromItsDirection_data()
    {
        QTest::addColumn<QString>("direction");
        QTest::addColumn<QPointF>("entering"); // ponto onde a imagem nova já chegou na metade
        QTest::addColumn<QPointF>("leaving");
        QTest::newRow("left") << QStringLiteral("left") << QPointF(0.1, 0.5) << QPointF(0.9, 0.5);
        QTest::newRow("right") << QStringLiteral("right") << QPointF(0.9, 0.5) << QPointF(0.1, 0.5);
        QTest::newRow("up") << QStringLiteral("up") << QPointF(0.5, 0.1) << QPointF(0.5, 0.9);
        QTest::newRow("down") << QStringLiteral("down") << QPointF(0.5, 0.9) << QPointF(0.5, 0.1);
    }

    // T-bar na metade de um Wipe: a imagem nova cobre o lado de onde ela entra.
    void wipeEntersFromItsDirection()
    {
        QFETCH(QString, direction);
        QFETCH(QPointF, entering);
        QFETCH(QPointF, leaving);
        resetToRed();
        TransitionSpec wipe = TransitionSpec::of(TransitionKind::Wipe, 800);
        wipe.wipeDirection = Transitions::directionFromName(direction).value();
        engine->setTransitionPosition(wipe, 0.5);
        const bool split = waitForProgram([&](const QImage &image) {
            return isBlue(at(image, entering.x(), entering.y())) && isRed(at(image, leaving.x(), leaving.y()));
        });
        QVERIFY2(split, qPrintable(QStringLiteral("entrando %1, saindo %2")
                                       .arg(at(lastProgram, entering.x(), entering.y()).name(),
                                            at(lastProgram, leaving.x(), leaving.y()).name())));
        engine->setTransitionPosition(wipe, 0.0);
    }

    // Dissolução aditiva: na metade as duas imagens estão inteiras, somadas (mais claro que o Fade).
    void mergeAddsBothImagesHalfway()
    {
        resetToRed();
        const TransitionSpec merge = TransitionSpec::of(TransitionKind::Merge, 1000);
        engine->setTransitionPosition(merge, 0.5);
        const auto bothFull = [](const QImage &image) {
            const QColor color = center(image);
            return color.red() > 200 && color.blue() > 200;
        };
        QVERIFY2(waitForProgram(bothFull), qPrintable(center(lastProgram).name()));
        engine->setTransitionPosition(merge, 0.0);
    }

    void stingerCutsAtItsCutPoint_data()
    {
        QTest::addColumn<QString>("unit");
        QTest::addColumn<int>("cutPoint");
        QTest::addColumn<int>("earliestCutMs"); // com folga para o quadro das miniaturas
        QTest::newRow("50%") << QStringLiteral("percent") << 50 << 350;
        QTest::newRow("800 ms") << QStringLiteral("ms") << 800 << 650;
    }

    // O program troca no ponto de corte, debaixo do vídeo, e a duração é a do vídeo (1 s), não
    // a do botão (300 ms).
    void stingerCutsAtItsCutPoint()
    {
        requireFfmpeg();
        QFETCH(QString, unit);
        QFETCH(int, cutPoint);
        QFETCH(int, earliestCutMs);
        const QString video = stingerVideo(QStringLiteral("stinger.mov"), true);
        QVERIFY(!video.isEmpty());
        resetToRed();
        const StingerRun run = runAutomatic(stinger(video, Transitions::cutPointUnitFromName(unit).value(), cutPoint));
        qInfo() << "azul em" << run.firstBlueMs << "ms, fim em" << run.finishedMs << "ms";
        QCOMPARE(run.fallbacks, 0);
        QVERIFY(run.sawGreenCorner); // o vídeo passou por cima
        QVERIFY2(run.firstBlueMs >= earliestCutMs, qPrintable(QString::number(run.firstBlueMs)));
        QVERIFY2(run.finishedMs >= 900, qPrintable(QString::number(run.finishedMs)));
        QVERIFY(run.firstBlueMs <= run.finishedMs);
        QVERIFY(waitForProgram([](const QImage &image) { return isBlue(center(image)); }));
    }

    // Arquivo que não existe: Fade com a mesma duração, sinal de fallback e o program troca.
    void missingStingerFallsBackToFade()
    {
        resetToRed();
        const StingerRun run =
            runAutomatic(stinger(dir.filePath(QStringLiteral("sumiu.mov")), CutPointUnit::Percent, 50));
        QCOMPARE(run.fallbacks, 1);
        QVERIFY(run.finishedMs >= 0);
        QVERIFY(!run.sawGreenCorner);
        QVERIFY(waitForProgram([](const QImage &image) { return isBlue(center(image)); }));
    }

    // Arquivo que existe mas não é vídeo: a libobs não abre, cai para Fade do mesmo jeito.
    void unreadableStingerFallsBackToFade()
    {
        const QString broken = dir.filePath(QStringLiteral("quebrado.mov"));
        QFile file(broken);
        QVERIFY(file.open(QIODevice::WriteOnly));
        file.write("isto não é um vídeo");
        file.close();
        resetToRed();
        const StingerRun run = runAutomatic(stinger(broken, CutPointUnit::Percent, 50));
        QCOMPARE(run.fallbacks, 1);
        QVERIFY(run.finishedMs >= 0);
        QVERIFY(waitForProgram([](const QImage &image) { return isBlue(center(image)); }));

        // Da segunda vez o 4clip já sabe que o arquivo não abre: cai para Fade na hora, sem
        // deixar o switcher ocupado esperando o vídeo de novo.
        resetToRed();
        const StingerRun again = runAutomatic(stinger(broken, CutPointUnit::Percent, 50));
        QCOMPARE(again.fallbacks, 1);
        QVERIFY2(again.fallbackMs >= 0 && again.fallbackMs < 500, qPrintable(QString::number(again.fallbackMs)));
    }

    // Um stinger pré-carregado começa na hora (transitionProgress já no startTransition); um
    // vídeo ainda não aberto espera. Uma lista nova sem ele solta o pré-carregado.
    void preloadedStingerStartsWithoutWaiting()
    {
        requireFfmpeg();
        const TransitionSpec cold = stinger(stingerVideo(QStringLiteral("frio.mov"), false), CutPointUnit::Percent, 50);
        const TransitionSpec warm =
            stinger(stingerVideo(QStringLiteral("pre-carregado.mov"), false), CutPointUnit::Percent, 50);
        QVERIFY(cold.stinger.hasVideo() && warm.stinger.hasVideo());

        QVERIFY(!startsAtOnce(cold)); // sem pré-carga: espera o vídeo abrir

        engine->preloadStingers({warm.stinger, warm.stinger}); // repetido: abre uma vez só
        QTest::qWait(ObsStinger::OpenTimeoutMs);
        QVERIFY(startsAtOnce(warm));

        QTest::qWait(300); // o stinger que acabou de rodar sai do ar
        engine->preloadStingers({cold.stinger}); // o preset novo não usa mais o `warm`
        QTest::qWait(ObsStinger::OpenTimeoutMs);
        QVERIFY(startsAtOnce(cold));
        QVERIFY(!startsAtOnce(warm));
        engine->preloadStingers({});
    }

    // Um stinger fora da lista, aberto no uso, fica guardado como antes da pré-carga: o fim da
    // transição seguinte (com outro stinger) não o solta.
    void stingerOutsideTheListStaysCached()
    {
        requireFfmpeg();
        const TransitionSpec listed = stinger(stingerVideo(QStringLiteral("da-lista.mov"), false), CutPointUnit::Percent, 50);
        const TransitionSpec outside = stinger(stingerVideo(QStringLiteral("fora.mov"), false), CutPointUnit::Percent, 50);
        engine->preloadStingers({listed.stinger});
        QTest::qWait(ObsStinger::OpenTimeoutMs);

        QVERIFY(!startsAtOnce(outside)); // primeiro uso: abre
        QVERIFY(startsAtOnce(listed));
        QVERIFY(startsAtOnce(outside));
        engine->preloadStingers({});
    }

    // Lista cheia (8 pontos de corte do mesmo vídeo) e um nono stinger usado: nenhum da lista é
    // despejado para abrir o nono, e o nono continua guardado entre um uso e outro.
    void fullListKeepsEveryPreloadedStinger()
    {
        requireFfmpeg();
        const QString video = stingerVideo(QStringLiteral("cheio.mov"), false);
        QVERIFY(!video.isEmpty());
        QList<StingerSettings> list;
        for (int percent = 10; percent <= 80; percent += 10)
            list.append(stinger(video, CutPointUnit::Percent, percent).stinger);
        engine->preloadStingers(list);
        QTest::qWait(2 * ObsStinger::OpenTimeoutMs);

        const TransitionSpec ninth = stinger(video, CutPointUnit::Percent, 90);
        QVERIFY(!startsAtOnce(ninth));
        QVERIFY(startsAtOnce(stinger(video, CutPointUnit::Percent, 10)));
        QVERIFY(startsAtOnce(ninth));
        QVERIFY(startsAtOnce(stinger(video, CutPointUnit::Percent, 80)));
        engine->preloadStingers({});
    }

    // A trilha é só som: um arquivo com imagem (capa de MP3, vídeo) não aparece no program.
    void stingerTrackWithPictureStaysHidden()
    {
        requireFfmpeg();
        TransitionSpec spec = stinger(stingerVideo(QStringLiteral("mudo-capa.mov"), false), CutPointUnit::Percent, 50);
        spec.stinger.audioPath = greenTrack(QStringLiteral("trilha-com-imagem.mp4"));
        QVERIFY(!spec.stinger.audioPath.isEmpty());
        resetToRed();
        const StingerRun run = runAutomatic(spec);
        QCOMPARE(run.fallbacks, 0);
        QVERIFY(!waitForProgram([](const QImage &image) { return isGreen(center(image)); }, 1500));
        QVERIFY(!run.sawGreenCenter);
    }

    void stingerSoundGoesOnlyToMaster_data()
    {
        QTest::addColumn<bool>("soundInVideo");
        QTest::newRow("som do vídeo") << true;
        QTest::newRow("trilha à parte") << false;
    }

    void stingerSoundGoesOnlyToMaster()
    {
        requireFfmpeg();
        QFETCH(bool, soundInVideo);
        TransitionSpec spec = stinger(stingerVideo(soundInVideo ? QStringLiteral("com-som.mov") : QStringLiteral("mudo.mov"), soundInVideo),
                                      CutPointUnit::Percent, 50);
        if (!soundInVideo)
            spec.stinger.audioPath = toneTrack(QStringLiteral("trilha.wav"));
        engine->setAudioOutputs({{0, QStringLiteral("master")}, {1, QStringLiteral("bus-a")}});
        resetToRed();
        const QHash<QString, float> peaks = listenWhile([&] { engine->startTransition(spec); }, 2500);
        engine->setProgramSource(Blue);
        engine->setAudioOutputs({});
        qInfo() << "pico no Master" << peaks.value(QStringLiteral("master")) << "no bus A"
                << peaks.value(QStringLiteral("bus-a"));
        QVERIFY(peaks.value(QStringLiteral("master")) > 0.05f);
        QCOMPARE(peaks.value(QStringLiteral("bus-a")), 0.0f);
    }
};

QTEST_MAIN(TestObsTransitions)
#include "tst_obstransitions.moc"

#include "AudioSettings.h"
#include "InputAudio.h"
#include "NdiAbi.h"
#include "NdiSource.h"
#include "ObsEngine.h"
#include "OutputSettings.h"
#include "fakendi/FakeNdiControl.h"

#include <QElapsedTimer>
#include <QImage>
#include <QSignalSpy>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QTest>

#include <algorithm>
#include <memory>

using namespace fourclip;
using fourclip::test::FakeNdiControl;
using fourclip::test::FakeNdiVideo;

namespace {

const QString FakeNdi = QStringLiteral(FOURCLIP_FAKE_NDI);
constexpr int FrameTimeoutMs = 8000;
constexpr int StateTimeoutMs = 2000;
constexpr int Opaque = 255;
constexpr InputId LogoInput = 3;
constexpr InputId CameraInput = 4;
const QString Camera = QStringLiteral("PULPITO-CAM (Câmera 1)");
// O tom do falso (-12 dB) com +12 dB de ganho chega ao Master em ~0 dB; o limiter em -6 dB o
// segura abaixo de 0,5. O áudio da libobs sem o Master (sem limiter) passaria de 0,9.
constexpr double ToneGainDb = 12.0;
constexpr double CeilingDb = -6.0;
constexpr float ToneHeard = 0.3f;
constexpr float BelowCeiling = 0.56f;
constexpr int LimiterSettleMs = 500;
constexpr int PeakWatchMs = 1000;

Input titleInput(InputId id, const QString &text)
{
    Input title;
    title.id = id;
    title.name = text;
    title.kind = InputKind::Title;
    title.slide = {text, QStringLiteral("Teste da saída NDI")};
    return title;
}

EngineOutputRequest ndiRequest(DisplayTarget::Kind kind, InputId input, int slot)
{
    EngineOutputRequest request;
    request.kind = EngineOutputKind::Ndi;
    request.source = {kind, input};
    request.name = QStringLiteral("4clip %1").arg(slot + 1);
    return request;
}

// PNG com a metade esquerda transparente (logo sobre o program).
QString halfTransparentPng(const QTemporaryDir &dir)
{
    QImage image(640, 360, QImage::Format_ARGB32);
    image.fill(Qt::transparent);
    for (int y = 0; y < image.height(); ++y) {
        for (int x = image.width() / 2; x < image.width(); ++x)
            image.setPixelColor(x, y, Qt::red);
    }
    const QString path = dir.filePath(QStringLiteral("logo.png"));
    image.save(path);
    return path;
}

Input logoInput(const QString &file)
{
    Input logo;
    logo.id = LogoInput;
    logo.name = QStringLiteral("Logo");
    logo.kind = InputKind::Image;
    logo.settings.insert(QStringLiteral("file"), file);
    logo.settings.insert(QStringLiteral("fit"), QStringLiteral("fill"));
    return logo;
}

Input cameraInput()
{
    NdiSource source;
    source.ndiName = Camera;
    Input input;
    input.id = CameraInput;
    input.name = QStringLiteral("Câmera NDI");
    input.kind = InputKind::Network;
    input.settings = source.toSettings();
    return input;
}

} // namespace

// Saída NDI com a libobs de verdade (build com FOURCLIP_WITH_LIBOBS; .app com a libobs dentro, como
// o tst_obscaptures) e o runtime falso do NDI, que guarda o que recebeu. Sem a libobs iniciando
// nesta máquina, pula.
class TestObsNdi : public QObject
{
    Q_OBJECT

private:
    FakeNdiControl fake{FakeNdi};
    QTemporaryDir dir;
    std::unique_ptr<ObsEngine> engine;
    QList<Input> inputs{titleInput(1, QStringLiteral("Bem-vindos")), titleInput(2, QStringLiteral("Avisos"))};

    // Liga `slot` e espera a confirmação do motor.
    bool startAndConfirm(int slot, const EngineOutputRequest &request)
    {
        QSignalSpy state(engine.get(), &Engine::engineOutputStateChanged);
        engine->startEngineOutput(slot, request);
        if (!state.wait(StateTimeoutMs))
            return false;
        return state.last().at(0).toInt() == slot && state.last().at(1).toBool();
    }

    bool videoArrives(ndi::VideoFourCc fourCc, int width, int height)
    {
        const int before = fake.lastVideo().frames;
        return QTest::qWaitFor(
            [&] {
                const FakeNdiVideo video = fake.lastVideo();
                return video.frames > before && video.fourCc == fourCc && video.xres == width && video.yres == height;
            },
            FrameTimeoutMs);
    }

private slots:
    void initTestCase()
    {
        QStandardPaths::setTestModeEnabled(true);
        QVERIFY(fake.loaded());
        fake.reset();
        ObsEngine::Options options;
        options.ndiLibraries = {FakeNdi};
        QString error;
        engine = ObsEngine::create(&error, options);
        if (!engine)
            QSKIP(qPrintable(QStringLiteral("libobs não iniciou: %1").arg(error)));
        Project project;
        project.name = QStringLiteral("Teste");
        project.inputs = inputs;
        project.program = 1;
        engine->loadProject(project);
        engine->setProgramSource(1);
    }

    void init()
    {
        if (engine)
            fake.reset();
    }

    void cleanup()
    {
        if (!engine)
            return;
        for (int slot = 0; slot < ExternalOutputCount; ++slot)
            engine->stopEngineOutput(slot);
        QTest::qWait(50); // as confirmações na fila
    }

    void cleanupTestCase() { engine.reset(); }

    void runtimeFromTheOptionsIsReady()
    {
        QCOMPARE(engine->ndiRuntime(), RuntimeState::Ready);
        QVERIFY(engine->supportsEngineOutput(EngineOutputKind::Ndi));
        QVERIFY(!engine->supportsEngineOutput(EngineOutputKind::Sdi));
    }

    void programGoesAsUyvyAndStopDestroysTheSender()
    {
        QVERIFY(startAndConfirm(0, ndiRequest(DisplayTarget::Kind::Program, NoInput, 0)));
        QCOMPARE(fake.lastSenderName(), QStringLiteral("4clip 1"));
        QVERIFY(videoArrives(ndi::FourCcUyvy, 1920, 1080));
        QCOMPARE(fake.lastVideo().lineStrideBytes, 1920 * 2);

        QSignalSpy state(engine.get(), &Engine::engineOutputStateChanged);
        engine->stopEngineOutput(0);
        QVERIFY(state.wait(StateTimeoutMs));
        QCOMPARE(state.first().at(1).toBool(), false);
        QCOMPARE(fake.sendersDestroyed(), 1);
    }

    void inputGoesAsBgraAndSwitchingKeepsTheSender()
    {
        QVERIFY(startAndConfirm(1, ndiRequest(DisplayTarget::Kind::Input, 2, 1)));
        QVERIFY(videoArrives(ndi::FourCcBgra, 1920, 1080));
        QCOMPARE(fake.lastVideo().lineStrideBytes, 1920 * 4);

        QVERIFY(startAndConfirm(1, ndiRequest(DisplayTarget::Kind::Program, NoInput, 1)));
        QVERIFY(videoArrives(ndi::FourCcUyvy, 1920, 1080));
        QVERIFY(startAndConfirm(1, ndiRequest(DisplayTarget::Kind::Preview, NoInput, 1)));
        QVERIFY(videoArrives(ndi::FourCcBgrx, 1920, 1080));
        QCOMPARE(fake.sendersCreated(), 1); // o receptor não perde a fonte na rede
        QCOMPARE(fake.sendersDestroyed(), 0);
    }

    // A key do vMix/OBS: o input com transparência sai em BGRA com o alfa de verdade.
    void inputKeepsTheAlphaForTheKey()
    {
        QVERIFY(dir.isValid());
        engine->addInput(logoInput(halfTransparentPng(dir)));
        QVERIFY(startAndConfirm(2, ndiRequest(DisplayTarget::Kind::Input, LogoInput, 2)));
        // A imagem pode levar alguns quadros para carregar.
        QTRY_VERIFY_WITH_TIMEOUT(fake.lastVideo().fourCc == ndi::FourCcBgra && fake.lastVideo().maxAlpha == Opaque,
                                 FrameTimeoutMs);
        QCOMPARE(fake.lastVideo().minAlpha, 0);
        engine->removeInput(LogoInput);
    }

    // Com o limiter do Master num teto baixo, o tom só passa abaixo dele se o áudio vier do Master.
    void audioComesFromTheMaster()
    {
        fake.setSources({{Camera, QString()}});
        engine->addInput(cameraInput());
        InputAudio loud;
        loud.gainDb = ToneGainDb;
        engine->setInputAudio(CameraInput, loud);
        AudioSettings limited;
        limited.limiter = true;
        limited.limiterCeilingDb = CeilingDb;
        engine->setAudioSettings(limited);
        engine->setProgramSource(CameraInput);
        QVERIFY(startAndConfirm(0, ndiRequest(DisplayTarget::Kind::Program, NoInput, 0)));

        QTRY_VERIFY2_WITH_TIMEOUT(fake.lastAudio().peak > ToneHeard,
                                  qPrintable(QStringLiteral("pico %1, blocos %2, som recebido %3")
                                                 .arg(fake.lastAudio().peak)
                                                 .arg(fake.lastAudio().blocks)
                                                 .arg(fake.receive().audioCaptured)),
                                  FrameTimeoutMs);
        QCOMPARE(fake.lastAudio().sampleRate, engine->audioSampleRate());
        QCOMPARE(fake.lastAudio().channels, 2);
        QCOMPARE(fake.lastAudio().fourCc, std::int32_t(ndi::FourCcFltp));
        QTest::qWait(LimiterSettleMs);
        float loudest = 0.0f;
        QElapsedTimer watch;
        watch.start();
        while (watch.elapsed() < PeakWatchMs) {
            loudest = std::max(loudest, fake.lastAudio().peak);
            QTest::qWait(5);
        }
        QVERIFY2(loudest < BelowCeiling, qPrintable(QStringLiteral("pico %1").arg(loudest)));

        engine->setProgramSource(1);
        engine->setAudioSettings(AudioSettings());
        engine->removeInput(CameraInput);
    }

    void formatChangeKeepsTheOutputOnTheAir()
    {
        QVERIFY(startAndConfirm(0, ndiRequest(DisplayTarget::Kind::Program, NoInput, 0)));
        QVERIFY(startAndConfirm(1, ndiRequest(DisplayTarget::Kind::Input, 1, 1)));
        QVERIFY(videoArrives(ndi::FourCcBgra, 1920, 1080));

        QSignalSpy format(engine.get(), &Engine::videoFormatChanged);
        engine->setVideoFormat(VideoFormat(1280, 720, 30.0), inputs);
        QCOMPARE(format.size(), 1); // setVideoFormat sempre avisa o formato que ficou valendo
        QVERIFY(videoArrives(ndi::FourCcBgra, 1280, 720));
        QVERIFY(videoArrives(ndi::FourCcUyvy, 1280, 720));

        engine->setVideoFormat(VideoFormat(1920, 1080, 30.0), inputs);
        QVERIFY(videoArrives(ndi::FourCcUyvy, 1920, 1080));
        QCOMPARE(fake.sendersCreated(), 2); // um por saída, mantidos nas duas trocas
        QCOMPARE(fake.sendersDestroyed(), 0);
    }

    void removedInputStopsItsOutput()
    {
        const Input extra = titleInput(5, QStringLiteral("Saída"));
        engine->addInput(extra);
        QVERIFY(startAndConfirm(2, ndiRequest(DisplayTarget::Kind::Input, 5, 2)));
        QVERIFY(videoArrives(ndi::FourCcBgra, 1920, 1080));

        QSignalSpy state(engine.get(), &Engine::engineOutputStateChanged);
        engine->removeInput(5);
        QVERIFY(state.wait(StateTimeoutMs));
        QCOMPARE(state.first().at(0).toInt(), 2);
        QCOMPARE(state.first().at(1).toBool(), false);
        QCOMPARE(fake.sendersDestroyed(), 1);
    }

    void unknownInputFailsWithAReason()
    {
        QSignalSpy state(engine.get(), &Engine::engineOutputStateChanged);
        QSignalSpy error(engine.get(), &Engine::errorOccurred);
        engine->startEngineOutput(3, ndiRequest(DisplayTarget::Kind::Input, 99, 3));
        QVERIFY(state.wait(StateTimeoutMs));
        QCOMPARE(state.first().at(1).toBool(), false);
        QCOMPARE(error.size(), 1);
        QVERIFY(error.first().first().toString().contains(QStringLiteral("NDI")));
        QCOMPARE(fake.sendersCreated(), fake.sendersDestroyed());
    }
};

QTEST_MAIN(TestObsNdi)
#include "tst_obsndi.moc"

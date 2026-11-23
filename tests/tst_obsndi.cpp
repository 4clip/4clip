#include "NdiAbi.h"
#include "ObsEngine.h"
#include "OutputSettings.h"
#include "fakendi/FakeNdiControl.h"

#include <QSignalSpy>
#include <QStandardPaths>
#include <QTest>

#include <memory>

using namespace take;
using take::test::FakeNdiControl;
using take::test::FakeNdiVideo;

namespace {

const QString FakeNdi = QStringLiteral(TAKE_FAKE_NDI);
constexpr int FrameTimeoutMs = 8000;
constexpr int StateTimeoutMs = 2000;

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
    request.name = QStringLiteral("Take %1").arg(slot + 1);
    return request;
}

} // namespace

// Saída NDI com a libobs de verdade (build com TAKE_WITH_LIBOBS; .app com a libobs dentro, como
// o tst_obscaptures) e o runtime falso do NDI, que guarda o que recebeu. Sem a libobs iniciando
// nesta máquina, pula.
class TestObsNdi : public QObject
{
    Q_OBJECT

private:
    FakeNdiControl fake{FakeNdi};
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
        QCOMPARE(fake.lastSenderName(), QStringLiteral("Take 1"));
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

    void audioComesFromTheMaster()
    {
        QVERIFY(startAndConfirm(0, ndiRequest(DisplayTarget::Kind::Program, NoInput, 0)));
        QTRY_VERIFY_WITH_TIMEOUT(fake.lastAudio().blocks > 0, FrameTimeoutMs);
        QCOMPARE(fake.lastAudio().sampleRate, engine->audioSampleRate());
        QCOMPARE(fake.lastAudio().channels, 2);
        QCOMPARE(fake.lastAudio().fourCc, std::int32_t(ndi::FourCcFltp));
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

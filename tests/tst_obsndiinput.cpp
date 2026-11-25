#include "InputSignal.h"
#include "NdiAbi.h"
#include "NdiSource.h"
#include "ObsEngine.h"
#include "fakendi/FakeNdiControl.h"

#include <QHash>
#include <QImage>
#include <QSignalSpy>
#include <QStandardPaths>
#include <QTest>

#include <memory>

using namespace fourclip;
using fourclip::test::FakeNdiControl;
using fourclip::test::FakeNdiReceive;

namespace {

const QString FakeNdi = QStringLiteral(FOURCLIP_FAKE_NDI);
const QString Camera = QStringLiteral("PULPITO-CAM (Câmera 1)");
const QString Lyrics = QStringLiteral("NOTEBOOK-MIDIA (Letras)");
const QString CameraAddress = QStringLiteral("192.168.0.21:5961");

constexpr InputId TitleInput = 1;
constexpr int SignalTimeoutMs = 8000;
constexpr int SoundTimeoutMs = 4000;
constexpr int SilenceMs = 1500;
constexpr int TallyTimeoutMs = 2000;
constexpr int DiscoveryTimeoutMs = 4000;
constexpr double AudibleDb = -40.0;
constexpr int FrameTimeoutMs = 2000;
constexpr int GrayLevel = 64;  // o cinza do falso (Y = 0x80) passa disto
constexpr int BlackLevel = 16; // o fundo preto do input fica abaixo disto

Input titleInput()
{
    Input title;
    title.id = TitleInput;
    title.name = QStringLiteral("Bem-vindos");
    title.kind = InputKind::Title;
    title.slide = {title.name, QStringLiteral("Teste do input NDI")};
    return title;
}

Input ndiInput(InputId id, const NdiSource &source)
{
    Input input;
    input.id = id;
    input.name = QStringLiteral("Câmera NDI %1").arg(id);
    input.kind = InputKind::Network;
    input.settings = source.toSettings();
    return input;
}

NdiSource camera()
{
    NdiSource source;
    source.ndiName = Camera;
    return source;
}

} // namespace

// Input NDI pelo ObsEngine com a libobs de verdade (build com FOURCLIP_WITH_LIBOBS; .app com a libobs
// dentro, como o tst_obsndi) e o runtime falso do NDI, que manda quadros sintéticos: sinal pelo
// contador, som só com "Receber o áudio da fonte", quadros sempre devolvidos, receiver destruído
// ao remover, tally por program e preview, e a busca de fontes. Pula se a libobs não iniciar.
class TestObsNdiInput : public QObject
{
    Q_OBJECT

private:
    FakeNdiControl fake{FakeNdi};
    std::unique_ptr<ObsEngine> engine;
    QHash<int, int> signalOf;
    QHash<InputId, InputAudioLevel> levels;

    bool waitForSignal(InputId input, InputSignal::Value wanted)
    {
        return QTest::qWaitFor([&] { return signalOf.value(input, -1) == int(wanted); }, SignalTimeoutMs);
    }

    // Tira o input e espera a libobs destruir a fonte (a destruição roda numa thread própria).
    bool removeAndWaitForTheReceiver(InputId input)
    {
        const int before = fake.receive().receiversDestroyed;
        engine->removeInput(input);
        return QTest::qWaitFor([&] { return fake.receive().receiversDestroyed > before; }, SignalTimeoutMs);
    }

    // Brilho do centro do quadro do input (fundo preto + fonte NDI); -1 se o quadro não veio.
    int centerGray(InputId input)
    {
        QSignalSpy ready(engine.get(), &Engine::inputFrameReady);
        engine->requestInputFrame(input);
        if (!ready.wait(FrameTimeoutMs))
            return -1;
        const QImage frame = ready.first().at(1).value<QImage>();
        return frame.isNull() ? -1 : qGray(frame.pixel(frame.width() / 2, frame.height() / 2));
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
        connect(engine.get(), &Engine::inputSignalChanged, this,
                [this](int input, int signal) { signalOf.insert(input, signal); });
        connect(engine.get(), &Engine::inputAudioLevels, this, [this](const QList<InputAudioLevel> &batch) {
            for (const InputAudioLevel &level : batch)
                levels.insert(level.input, level);
        });
        Project project;
        project.name = QStringLiteral("Teste do input NDI");
        project.inputs = {titleInput()};
        project.program = TitleInput;
        engine->loadProject(project);
        engine->setProgramSource(TitleInput);
    }

    void init()
    {
        if (!engine)
            return;
        fake.reset();
        fake.setSources({{Camera, CameraAddress}});
        signalOf.clear();
        levels.clear();
    }

    void cleanupTestCase() { engine.reset(); }

    void runtimeIsReady() { QCOMPARE(engine->ndiRuntime(), RuntimeState::Ready); }

    void sourceOnTheNetworkGoesLive()
    {
        constexpr InputId Id = 10;
        engine->addInput(ndiInput(Id, camera()));
        QVERIFY(waitForSignal(Id, InputSignal::Live));
        QCOMPARE(fake.lastReceiverSource(), Camera);
        const FakeNdiReceive receive = fake.receive();
        QCOMPARE(receive.bandwidth, int(ndi::BandwidthHighest));
        QCOMPARE(receive.color, int(ndi::ColorUyvyBgra));
        QVERIFY(receive.videoCaptured > 0);
        QVERIFY(removeAndWaitForTheReceiver(Id));
    }

    void lowBandwidthIsAskedOfTheSource()
    {
        constexpr InputId Id = 11;
        NdiSource low = camera();
        low.bandwidth = NdiSource::Bandwidth::Low;
        engine->addInput(ndiInput(Id, low));
        QTRY_COMPARE_WITH_TIMEOUT(fake.receive().receiversCreated, 1, SignalTimeoutMs);
        QCOMPARE(fake.receive().bandwidth, int(ndi::BandwidthLowest));
        QVERIFY(removeAndWaitForTheReceiver(Id));
    }

    void sourceThatStopsIsLost()
    {
        constexpr InputId Id = 12;
        engine->addInput(ndiInput(Id, camera()));
        QVERIFY(waitForSignal(Id, InputSignal::Live));
        QTRY_VERIFY_WITH_TIMEOUT(centerGray(Id) > GrayLevel, SignalTimeoutMs);
        fake.setSources({});
        QVERIFY(waitForSignal(Id, InputSignal::Lost));
        // Sem vídeo, o input fica preto: não congela no último quadro recebido.
        QVERIFY(centerGray(Id) >= 0);
        QVERIFY(centerGray(Id) < BlackLevel);
        fake.setSources({{Camera, CameraAddress}});
        QVERIFY(waitForSignal(Id, InputSignal::Live));
        QTRY_VERIFY_WITH_TIMEOUT(centerGray(Id) > GrayLevel, SignalTimeoutMs);
        QVERIFY(removeAndWaitForTheReceiver(Id));
    }

    void removingJoinsTheThreadAndFreesEveryFrame()
    {
        constexpr InputId Id = 13;
        engine->addInput(ndiInput(Id, camera()));
        QVERIFY(waitForSignal(Id, InputSignal::Live));
        QVERIFY(removeAndWaitForTheReceiver(Id));
        const FakeNdiReceive receive = fake.receive();
        QCOMPARE(receive.receiversDestroyed, receive.receiversCreated);
        QCOMPARE(receive.videoFreed, receive.videoCaptured);
        QCOMPARE(receive.audioFreed, receive.audioCaptured);
    }

    void soundArrivesWithReceiveAudio()
    {
        constexpr InputId Id = 14;
        engine->addInput(ndiInput(Id, camera()));
        engine->setProgramSource(Id);
        engine->setMeteredInputs({Id});
        QTRY_VERIFY_WITH_TIMEOUT(levels.value(Id).hasAudio && levels.value(Id).leftDb > AudibleDb,
                                 SoundTimeoutMs);
        engine->setMeteredInputs({});
        engine->setProgramSource(TitleInput);
        QVERIFY(removeAndWaitForTheReceiver(Id));
    }

    void noSoundWithoutReceiveAudio()
    {
        constexpr InputId Id = 15;
        NdiSource quiet = camera();
        quiet.receiveAudio = false;
        engine->addInput(ndiInput(Id, quiet));
        engine->setProgramSource(Id);
        engine->setMeteredInputs({Id});
        QVERIFY(waitForSignal(Id, InputSignal::Live)); // o vídeo chega
        QTest::qWait(SilenceMs);
        QTRY_VERIFY_WITH_TIMEOUT(levels.contains(Id), SoundTimeoutMs);
        QCOMPARE(levels.value(Id).leftDb, AudioVolume::MinDb);
        engine->setMeteredInputs({});
        engine->setProgramSource(TitleInput);
        QVERIFY(removeAndWaitForTheReceiver(Id));
    }

    void tallyFollowsProgramAndPreview()
    {
        constexpr InputId Id = 16;
        engine->addInput(ndiInput(Id, camera()));
        engine->setPreviewSource(Id);
        QTRY_VERIFY_WITH_TIMEOUT(fake.receive().tallyPreview && !fake.receive().tallyProgram, TallyTimeoutMs);

        engine->setProgramSource(Id);
        engine->setPreviewSource(TitleInput);
        QTRY_VERIFY_WITH_TIMEOUT(fake.receive().tallyProgram && !fake.receive().tallyPreview, TallyTimeoutMs);

        engine->setProgramSource(TitleInput);
        QTRY_VERIFY_WITH_TIMEOUT(!fake.receive().tallyProgram && !fake.receive().tallyPreview, TallyTimeoutMs);
        QVERIFY(removeAndWaitForTheReceiver(Id));
    }

    void tallyOffNeverLightsTheCamera()
    {
        constexpr InputId Id = 17;
        NdiSource dark = camera();
        dark.tally = false;
        engine->addInput(ndiInput(Id, dark));
        engine->setProgramSource(Id);
        QVERIFY(waitForSignal(Id, InputSignal::Live)); // a thread já passou pelo tally
        QCOMPARE(fake.receive().tallyCalls, 0);
        engine->setProgramSource(TitleInput);
        QVERIFY(removeAndWaitForTheReceiver(Id));
    }

    void inputWithoutSourceDoesNotReceive()
    {
        constexpr InputId Id = 18;
        engine->addInput(ndiInput(Id, NdiSource()));
        QTest::qWait(SilenceMs);
        QCOMPARE(fake.receive().receiversCreated, 0); // placeholder, sem fonte NDI
        QVERIFY(!signalOf.contains(Id));
        engine->removeInput(Id);
    }

    void discoveryAnnouncesTheSourcesAndStops()
    {
        fake.setSources({{Camera, CameraAddress}, {Lyrics, QString()}});
        QSignalSpy sources(engine.get(), &Engine::ndiSourcesChanged);
        engine->setNdiDiscovery(true);
        QCOMPARE(fake.findersCreated(), 1);
        QVERIFY(sources.wait(DiscoveryTimeoutMs));
        const auto first = sources.first().first().value<QList<NdiSourceInfo>>();
        QCOMPARE(first.size(), 2);
        QCOMPARE(first.first().name, Camera);
        QCOMPARE(first.first().address, CameraAddress);

        fake.setSources({{Camera, CameraAddress}});
        QVERIFY(sources.wait(DiscoveryTimeoutMs));
        QCOMPARE(sources.last().first().value<QList<NdiSourceInfo>>().size(), 1);

        engine->setNdiDiscovery(false);
        QCOMPARE(fake.findersDestroyed(), 1);
    }
};

QTEST_MAIN(TestObsNdiInput)
#include "tst_obsndiinput.moc"

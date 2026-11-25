#include "InputSignal.h"
#include "NdiAbi.h"
#include "NdiFinder.h"
#include "NdiLibraryPaths.h"
#include "NdiReceiver.h"
#include "NdiRuntime.h"
#include "NdiSender.h"
#include "NdiSource.h"
#include "ObsEngine.h"

#include <QElapsedTimer>
#include <QHash>
#include <QImage>
#include <QSignalSpy>
#include <QStandardPaths>
#include <QTest>
#include <QTimer>

#include <algorithm>
#include <cmath>
#include <memory>
#include <vector>

using namespace fourclip;

namespace {

constexpr InputId TitleInput = 1;
constexpr InputId NdiInput = 2;
constexpr int ProgramSlot = 3; // "4clip 4": longe das saídas que um 4clip aberto usaria primeiro
constexpr int StateTimeoutMs = 4000;
constexpr int DiscoveryTimeoutMs = 20000;
constexpr int ReceiveTimeoutMs = 20000;
constexpr int SignalTimeoutMs = 15000;
constexpr int CaptureWaitMs = 500;
constexpr int FramesWanted = 5;
constexpr int BrightLuma = 120; // texto branco do Título; tela preta fica em 16
constexpr double AudibleDb = -40.0;

// Gerador de teste do próprio teste: barras coloridas em UYVY 640x360 e um seno de 1 kHz.
constexpr int PatternWidth = 640;
constexpr int PatternHeight = 360;
constexpr int PatternFps = 30;
constexpr int PatternSampleRate = 48000;
constexpr int PatternSamples = PatternSampleRate / PatternFps;
constexpr double ToneHz = 1000.0;
constexpr double ToneLevel = 0.5;
const QString PatternName = QStringLiteral("4clip Teste NDI");

Input titleInput()
{
    Input title;
    title.id = TitleInput;
    title.name = QStringLiteral("Bem-vindos");
    title.kind = InputKind::Title;
    title.slide = {title.name, QStringLiteral("Teste NDI de verdade")};
    return title;
}

// O que um receptor NDI de verdade recebeu: tamanho, formato, brilho máximo e o áudio.
struct Received : NdiFrameSink
{
    int videoFrames = 0;
    int audioFrames = 0;
    int xres = 0;
    int yres = 0;
    int fourCc = 0;
    int maxLuma = 0;
    int sampleRate = 0;
    int channels = 0;

    void receiveVideo(const ndi::VideoFrameV2 &frame) override
    {
        ++videoFrames;
        xres = frame.xres;
        yres = frame.yres;
        fourCc = frame.fourCc;
        if (frame.fourCc == ndi::FourCcUyvy)
            maxLuma = std::max(maxLuma, brightestY(frame));
    }

    void receiveAudio(const ndi::AudioFrameV3 &frame) override
    {
        ++audioFrames;
        sampleRate = frame.sampleRate;
        channels = frame.channels;
    }

    // UYVY: o Y é o segundo byte de cada par.
    static int brightestY(const ndi::VideoFrameV2 &frame)
    {
        int brightest = 0;
        for (int y = 0; y < frame.yres; y += 8) {
            const std::uint8_t *line = frame.data + std::size_t(y) * std::size_t(frame.lineStrideBytes);
            for (int x = 1; x < frame.xres * 2; x += 2)
                brightest = std::max(brightest, int(line[x]));
        }
        return brightest;
    }
};

// Um sender de teste: barras e tom, no ritmo de um QTimer.
class PatternSender
{
public:
    explicit PatternSender(const ndi::NdiApi &api)
        : m_sender(NdiSender::create(api, PatternName))
        , m_picture(std::size_t(PatternWidth) * PatternHeight * 2)
        , m_sound(std::size_t(PatternSamples) * 2)
    {
        paintBars();
        for (int i = 0; i < PatternSamples; ++i) {
            const float sample = float(ToneLevel * std::sin(2.0 * M_PI * ToneHz * i / PatternSampleRate));
            m_sound[std::size_t(i)] = sample;
            m_sound[std::size_t(PatternSamples + i)] = sample;
        }
        m_timer.setInterval(1000 / PatternFps);
        QObject::connect(&m_timer, &QTimer::timeout, [this] { sendOne(); });
        m_timer.start();
    }

    bool valid() const { return m_sender != nullptr; }
    QString networkName() const { return m_sender ? m_sender->networkName() : QString(); }

private:
    void paintBars()
    {
        // Y, U, V de oito barras (branco, amarelo, ciano, verde, magenta, vermelho, azul, preto).
        static constexpr std::uint8_t Bars[8][3] = {{235, 128, 128}, {210, 16, 146}, {170, 166, 16}, {145, 54, 34},
                                                    {106, 202, 222}, {81, 90, 240},  {41, 240, 110}, {16, 128, 128}};
        for (int y = 0; y < PatternHeight; ++y) {
            for (int x = 0; x < PatternWidth; x += 2) {
                const auto &bar = Bars[x * 8 / PatternWidth];
                std::uint8_t *pair = m_picture.data() + (std::size_t(y) * PatternWidth + std::size_t(x)) * 2;
                pair[0] = bar[1];
                pair[1] = bar[0];
                pair[2] = bar[2];
                pair[3] = bar[0];
            }
        }
    }

    void sendOne()
    {
        if (!m_sender)
            return;
        ndi::VideoFrameV2 video{};
        video.xres = PatternWidth;
        video.yres = PatternHeight;
        video.fourCc = ndi::FourCcUyvy;
        video.frameRateN = PatternFps;
        video.frameRateD = 1;
        video.frameFormat = ndi::FrameProgressive;
        video.timecode = ndi::TimecodeSynthesize;
        video.data = m_picture.data();
        video.lineStrideBytes = PatternWidth * 2;
        m_sender->sendVideo(video);

        ndi::AudioFrameV3 audio{};
        audio.sampleRate = PatternSampleRate;
        audio.channels = 2;
        audio.samples = PatternSamples;
        audio.timecode = ndi::TimecodeSynthesize;
        audio.fourCc = ndi::FourCcFltp;
        audio.data = reinterpret_cast<std::uint8_t *>(m_sound.data());
        audio.channelStrideBytes = PatternSamples * int(sizeof(float));
        m_sender->sendAudio(audio);
    }

    std::unique_ptr<NdiSender> m_sender;
    std::vector<std::uint8_t> m_picture;
    std::vector<float> m_sound;
    QTimer m_timer;
};

} // namespace

// Teste de verdade, manual: o ObsEngine com a libobs e o runtime do NDI instalado neste computador
// (NDI Tools), e um receptor/sender do próprio teste com a mesma libndi. O tráfego fica nesta
// máquina. Só roda com FOURCLIP_NDI_REAL=1 (fora disso pula): depende do NDI Tools e da permissão de
// rede local do macOS, que não existem nas máquinas de build.
class TestObsNdiReal : public QObject
{
    Q_OBJECT

private:
    std::unique_ptr<NdiRuntime> runtime; // o "outro computador": receptor e sender de teste
    std::unique_ptr<ObsEngine> engine;
    QHash<int, int> signalOf;
    QHash<InputId, InputAudioLevel> levels;

    // Espera aparecer na rede uma fonte cujo nome termina com "(nome)"; devolve o nome completo.
    QString waitForSource(const QString &senderName)
    {
        const std::unique_ptr<NdiFinder> finder = NdiFinder::create(*runtime->api());
        if (!finder)
            return {};
        const QString suffix = QStringLiteral("(%1)").arg(senderName);
        QString found;
        // Sem achar, `found` fica vazio e quem chama falha com o motivo.
        static_cast<void>(QTest::qWaitFor(
            [&] {
                for (const NdiSourceInfo &source : finder->sources()) {
                    if (source.name.endsWith(suffix))
                        found = source.name;
                }
                return !found.isEmpty();
            },
            DiscoveryTimeoutMs));
        return found;
    }

    Received receive(const QString &source)
    {
        Received received;
        const std::unique_ptr<NdiReceiver> receiver =
            NdiReceiver::create(*runtime->api(), source, ndi::BandwidthHighest);
        if (!receiver)
            return received;
        QElapsedTimer clock;
        clock.start();
        while (clock.elapsed() < ReceiveTimeoutMs
               && (received.videoFrames < FramesWanted || received.audioFrames < FramesWanted)) {
            receiver->capture(CaptureWaitMs, received);
            QCoreApplication::processEvents();
        }
        return received;
    }

private slots:
    void initTestCase()
    {
        if (qEnvironmentVariable("FOURCLIP_NDI_REAL") != QLatin1String("1"))
            QSKIP("Teste manual: rode com FOURCLIP_NDI_REAL=1 num computador com o NDI Tools.");
        QStandardPaths::setTestModeEnabled(true);
        QString error;
        engine = ObsEngine::create(&error, ObsEngine::Options{});
        if (!engine)
            QSKIP(qPrintable(QStringLiteral("libobs não iniciou: %1").arg(error)));
        if (engine->ndiRuntime() != RuntimeState::Ready)
            QSKIP("O NDI não está instalado neste computador.");
        runtime = std::make_unique<NdiRuntime>(NdiLibraryPaths::standard());
        QCOMPARE(runtime->state(), RuntimeState::Ready);
        qInfo("NDI em uso: %s (%s)", qPrintable(runtime->libraryPath()), qPrintable(runtime->version()));
        connect(engine.get(), &Engine::inputSignalChanged, this,
                [this](int input, int signal) { signalOf.insert(input, signal); });
        connect(engine.get(), &Engine::inputAudioLevels, this, [this](const QList<InputAudioLevel> &batch) {
            for (const InputAudioLevel &level : batch)
                levels.insert(level.input, level);
        });
        Project project;
        project.name = QStringLiteral("Teste NDI de verdade");
        project.inputs = {titleInput()};
        project.program = TitleInput;
        engine->loadProject(project);
        engine->setProgramSource(TitleInput);
    }

    void cleanupTestCase()
    {
        engine.reset(); // antes do runtime do teste: cada um chama o seu NDIlib_destroy
        runtime.reset();
    }

    // A saída NDI do program é achada e recebida por outro receptor: 1080p UYVY, imagem que não é
    // preta, e o som do Master em 48 kHz estéreo.
    void programOutputIsReceivedOnTheNetwork()
    {
        EngineOutputRequest request;
        request.kind = EngineOutputKind::Ndi;
        request.source = {DisplayTarget::Kind::Program, NoInput};
        request.name = QStringLiteral("4clip %1").arg(ProgramSlot + 1);
        QSignalSpy state(engine.get(), &Engine::engineOutputStateChanged);
        engine->startEngineOutput(ProgramSlot, request);
        QVERIFY(state.wait(StateTimeoutMs));
        QVERIFY(state.last().at(1).toBool());

        const QString source = waitForSource(request.name);
        QVERIFY2(!source.isEmpty(), "a saída do 4clip não apareceu na rede (permissão de rede local?)");
        qInfo("Fonte achada: %s", qPrintable(source));
        const Received received = receive(source);
        qInfo("Recebido: %d quadros %dx%d fourcc %08x, Y máximo %d; %d blocos de áudio %d Hz %d canais",
              received.videoFrames, received.xres, received.yres, unsigned(received.fourCc), received.maxLuma,
              received.audioFrames, received.sampleRate, received.channels);
        QVERIFY(received.videoFrames >= FramesWanted);
        QCOMPARE(received.xres, 1920);
        QCOMPARE(received.yres, 1080);
        QCOMPARE(received.fourCc, int(ndi::FourCcUyvy));
        QVERIFY(received.maxLuma > BrightLuma);
        QVERIFY(received.audioFrames >= FramesWanted);
        QCOMPARE(received.sampleRate, 48000);
        QCOMPARE(received.channels, 2);

        engine->stopEngineOutput(ProgramSlot);
        QVERIFY(state.wait(StateTimeoutMs));
    }

    // O caminho inverso: um sender de teste na rede entra num input NDI do 4clip, com sinal no ar,
    // quadro que não é preto e o som da fonte.
    void inputReceivesATestSender()
    {
        PatternSender pattern(*runtime->api());
        QVERIFY(pattern.valid());
        const QString source = waitForSource(PatternName);
        QVERIFY2(!source.isEmpty(), "o sender de teste não apareceu na rede (permissão de rede local?)");
        qInfo("Fonte de teste: %s", qPrintable(source));

        NdiSource settings;
        settings.ndiName = source;
        Input input;
        input.id = NdiInput;
        input.name = QStringLiteral("Barras NDI");
        input.kind = InputKind::Network;
        input.settings = settings.toSettings();
        engine->addInput(input);
        engine->setProgramSource(NdiInput);
        engine->setMeteredInputs({NdiInput});
        QTRY_COMPARE_WITH_TIMEOUT(signalOf.value(NdiInput, -1), int(InputSignal::Live), SignalTimeoutMs);
        QTRY_VERIFY_WITH_TIMEOUT(levels.value(NdiInput).hasAudio && levels.value(NdiInput).leftDb > AudibleDb,
                                 SignalTimeoutMs);

        QSignalSpy frame(engine.get(), &Engine::inputFrameReady);
        engine->requestInputFrame(NdiInput);
        QVERIFY(frame.wait(StateTimeoutMs));
        const QImage image = frame.last().at(1).value<QImage>();
        qInfo("Quadro do input: %dx%d", image.width(), image.height());
        QVERIFY(!image.isNull());
        // A primeira barra é branca e a última, preta.
        QVERIFY(qGray(image.pixel(image.width() / 16, image.height() / 2)) > 180);
        QVERIFY(qGray(image.pixel(image.width() * 15 / 16, image.height() / 2)) < 60);

        engine->setMeteredInputs({});
        engine->setProgramSource(TitleInput);
        engine->removeInput(NdiInput);
    }
};

QTEST_MAIN(TestObsNdiReal)
#include "tst_obsndireal.moc"

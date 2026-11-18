#include "AudioRing.h"
#include "AudioSinkPort.h"
#include "ObsEngine.h"

#include <QElapsedTimer>
#include <QHash>
#include <QStandardPaths>
#include <QTest>

#include <algorithm>
#include <cmath>
#include <memory>
#include <vector>

using namespace take;

namespace {

// "Dispositivos" dos testes: em vez de tocar, guarda o anel que a placa leria. Nada sai nos
// alto-falantes de quem roda o teste.
struct CapturedRings
{
    QHash<QString, AudioRing *> byDevice;
    QHash<QString, int> opens;
    QString refusing; // este dispositivo recusa abrir (formato, placa travada)
};

class CaptureSink final : public AudioSinkPort
{
public:
    explicit CaptureSink(CapturedRings &rings)
        : m_rings(rings)
    {
    }
    ~CaptureSink() override { close(); }

    bool open(const QString &deviceId, AudioRing *ring, int) override
    {
        ++m_rings.opens[deviceId];
        if (deviceId == m_rings.refusing)
            return false;
        m_device = deviceId;
        m_rings.byDevice.insert(deviceId, ring);
        return true;
    }
    void close() override
    {
        if (!m_device.isEmpty())
            m_rings.byDevice.remove(m_device);
        m_device.clear();
    }
    bool isOpen() const override { return !m_device.isEmpty(); }

private:
    CapturedRings &m_rings;
    QString m_device;
};

struct Listened
{
    int frames = 0;
    float peak = 0.0f;
};

} // namespace

// Mixagens da libobs tocando em "dispositivos" (raw audio callback → anel → porta falsa), com a
// libobs de verdade (só no build com TAKE_WITH_LIBOBS). Um vídeo com som no program chega ao
// Master e não ao bus A: o som dos inputs vai só para o Master. Pula se a libobs não iniciar.
class TestObsAudio : public QObject
{
    Q_OBJECT

private:
    static constexpr int ListenMs = 4000;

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

    // Lê o que chegou ao anel de cada dispositivo durante `ms`.
    QHash<QString, Listened> listen(int ms)
    {
        QHash<QString, Listened> heard;
        std::vector<float> buffer(2048 * AudioRing::Channels);
        QElapsedTimer clock;
        clock.start();
        while (clock.elapsed() < ms) {
            QTest::qWait(20);
            for (auto it = rings.byDevice.cbegin(); it != rings.byDevice.cend(); ++it) {
                Listened &listened = heard[it.key()];
                int read = 0;
                while ((read = it.value()->read(buffer.data(), 2048)) > 0) {
                    listened.frames += read;
                    for (int i = 0; i < read * AudioRing::Channels; ++i)
                        listened.peak = std::max(listened.peak, std::fabs(buffer[std::size_t(i)]));
                }
            }
        }
        return heard;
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
        const QHash<QString, Listened> heard = listen(ListenMs);

        const Listened master = heard.value(QStringLiteral("master"));
        const Listened busA = heard.value(QStringLiteral("bus-a"));
        qInfo() << "Master:" << master.frames << "quadros, pico" << master.peak << "| bus A:" << busA.frames
                << "quadros, pico" << busA.peak;
        QVERIFY2(master.frames > DefaultAudioSampleRate, "a mixagem 0 não chegou ao anel");
        QVERIFY2(master.peak > 0.01f, "o Master chegou mudo");
        QVERIFY2(busA.frames > DefaultAudioSampleRate, "a mixagem 1 não chegou ao anel");
        QCOMPARE(busA.peak, 0.0f); // nenhum canal roteado ao bus A; o vídeo vai só ao Master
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

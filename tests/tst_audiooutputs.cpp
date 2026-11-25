#include "AudioMixOutputs.h"
#include "AudioRing.h"
#include "AudioRingReader.h"

#include <QSet>
#include <QTest>

#include <memory>
#include <vector>

using namespace fourclip;

namespace {

// O "computador" dos testes: quais saídas existem e o que cada porta abriu. Nada toca som.
struct FakeDevices
{
    QSet<QString> present;
    int opens = 0;
    int closes = 0;
    QStringList playing; // dispositivos abertos agora (um por porta)
};

class FakeSink final : public AudioSinkPort
{
public:
    explicit FakeSink(FakeDevices &devices)
        : m_devices(devices)
    {
    }
    ~FakeSink() override { close(); }

    bool open(const QString &deviceId, AudioRing *ring, int) override
    {
        close();
        ++m_devices.opens;
        if (!ring || !m_devices.present.contains(deviceId))
            return false;
        m_device = deviceId;
        m_devices.playing.append(deviceId);
        return true;
    }
    void close() override
    {
        if (m_device.isEmpty())
            return;
        ++m_devices.closes;
        m_devices.playing.removeOne(m_device);
        m_device.clear();
    }
    bool isOpen() const override { return !m_device.isEmpty() && m_devices.present.contains(m_device); }

private:
    FakeDevices &m_devices;
    QString m_device;
};

// Captura falsa: conta quantas existem por mixagem (a de verdade é o raw callback da libobs).
struct TapCounter
{
    QList<int> live;
    QList<InputId> inputs; // capturas de solo vivas, pelo input
    bool inputsHaveSound = true; // false: a fábrica do solo não acha fonte com som
};

class FakeTap final : public AudioTap
{
public:
    FakeTap(TapCounter &counter, int mix)
        : m_counter(counter)
        , m_mix(mix)
    {
        m_counter.live.append(mix);
    }
    ~FakeTap() override { m_counter.live.removeOne(m_mix); }

private:
    TapCounter &m_counter;
    int m_mix;
};

// Captura falsa do solo de um input (a de verdade é o audio capture callback da fonte).
class FakeInputTap final : public AudioTap
{
public:
    FakeInputTap(TapCounter &counter, InputId input)
        : m_counter(counter)
        , m_input(input)
    {
        m_counter.inputs.append(input);
    }
    ~FakeInputTap() override { m_counter.inputs.removeOne(m_input); }

private:
    TapCounter &m_counter;
    InputId m_input;
};

} // namespace

// Anel entre a thread de áudio da libobs e a placa, e as mixagens tocando em dispositivos
// (buses com saída física, fones) com portas e capturas falsas.
class TestAudioOutputs : public QObject
{
    Q_OBJECT

private:
    FakeDevices devices;
    TapCounter taps;

    std::unique_ptr<AudioMixOutputs> makeOutputs()
    {
        return std::make_unique<AudioMixOutputs>(
            [this] { return std::make_unique<FakeSink>(devices); },
            [this](int mix, AudioRing &) { return std::make_unique<FakeTap>(taps, mix); }, DefaultAudioSampleRate,
            [this](InputId input, AudioRing &) -> std::unique_ptr<AudioTap> {
                if (!taps.inputsHaveSound)
                    return nullptr;
                return std::make_unique<FakeInputTap>(taps, input);
            });
    }

    static AudioOutputRoute phones() { return {0, QStringLiteral("usb-3-4")}; }
    static AudioOutputRoute busA() { return {1, QStringLiteral("usb-1-2")}; }

    static std::vector<float> ramp(int frames, float start)
    {
        std::vector<float> samples(static_cast<std::size_t>(frames));
        for (int i = 0; i < frames; ++i)
            samples[std::size_t(i)] = start + float(i);
        return samples;
    }

private slots:
    void init()
    {
        devices = FakeDevices{{QStringLiteral("usb-1-2"), QStringLiteral("usb-3-4")}, 0, 0, {}};
        taps = {};
    }

    // --- Anel ---

    void ringKeepsOrderAndInterleaves()
    {
        AudioRing ring(8);
        const std::vector<float> left = ramp(3, 0);
        const std::vector<float> right = ramp(3, 100);
        QCOMPARE(ring.write(left.data(), right.data(), 3), 3);
        float out[6] = {};
        QCOMPARE(ring.read(out, 3), 3);
        QCOMPARE(out[0], 0.0f);
        QCOMPARE(out[1], 100.0f);
        QCOMPARE(out[4], 2.0f);
        QCOMPARE(out[5], 102.0f);
        QCOMPARE(ring.read(out, 3), 0);
    }

    void ringDropsWhenReaderIsLateAndNeverBlocks()
    {
        AudioRing ring(4);
        const std::vector<float> samples = ramp(6, 0);
        QCOMPARE(ring.write(samples.data(), samples.data(), 6), 4);
        QCOMPARE(ring.droppedFrames(), quint64(2));
        QCOMPARE(ring.available(), 4);
        float out[8] = {};
        QCOMPARE(ring.read(out, 4), 4);
        QCOMPARE(out[6], 3.0f); // os mais novos é que caíram
    }

    void ringWrapsAround()
    {
        AudioRing ring(4);
        float out[8] = {};
        for (int round = 0; round < 5; ++round) {
            const std::vector<float> samples = ramp(3, float(round * 10));
            QCOMPARE(ring.write(samples.data(), nullptr, 3), 3); // mono: repete o esquerdo
            QCOMPARE(ring.read(out, 3), 3);
            QCOMPARE(out[4], float(round * 10 + 2));
            QCOMPARE(out[5], float(round * 10 + 2));
        }
        QCOMPARE(ring.droppedFrames(), quint64(0));
    }

    void ringDiscardSkipsBacklog()
    {
        AudioRing ring(16);
        const std::vector<float> samples = ramp(10, 0);
        ring.write(samples.data(), samples.data(), 10);
        ring.discard();
        QCOMPARE(ring.available(), 0);
    }

    // --- Solo nos fones ---

    void soloSwapsOnlyThatRouteTapWithoutReopening()
    {
        auto outputs = makeOutputs();
        outputs->apply({busA(), phones()});
        const int opens = devices.opens;
        outputs->setSolo(phones(), 7);
        QCOMPARE(devices.opens, opens);
        QCOMPARE(devices.closes, 0);
        QCOMPARE(taps.live, (QList<int>{1})); // o bus continua com a mixagem
        QCOMPARE(taps.inputs, (QList<InputId>{7}));
        QCOMPARE(outputs->soloInput(), 7);
        QCOMPARE(outputs->playing().size(), 2);
    }

    void soloOffRestoresMixTap()
    {
        auto outputs = makeOutputs();
        outputs->apply({phones()});
        outputs->setSolo(phones(), 7);
        outputs->setSolo(phones(), NoInput);
        QVERIFY(taps.inputs.isEmpty());
        QCOMPARE(taps.live, (QList<int>{0}));
        QCOMPARE(outputs->soloInput(), NoInput);
    }

    void newSoloReplacesPreviousSolo()
    {
        auto outputs = makeOutputs();
        outputs->apply({busA(), phones()});
        outputs->setSolo(phones(), 7);
        outputs->setSolo(phones(), 8);
        QCOMPARE(taps.inputs, (QList<InputId>{8}));
        outputs->setSolo(busA(), 9); // os fones mudaram de rota: a antiga volta à mixagem
        QCOMPARE(taps.inputs, (QList<InputId>{9}));
        QCOMPARE(taps.live, (QList<int>{0}));
    }

    void routeCreatedLaterStartsInSolo()
    {
        auto outputs = makeOutputs();
        outputs->setSolo(phones(), 7);
        QVERIFY(taps.inputs.isEmpty());
        outputs->apply({phones()});
        QCOMPARE(taps.inputs, (QList<InputId>{7}));
        QVERIFY(taps.live.isEmpty());
    }

    void suspendedSoloHasNoInputTapUntilResumed()
    {
        auto outputs = makeOutputs();
        outputs->apply({phones()});
        outputs->setSolo(phones(), 7);
        outputs->suspendSolo();
        QVERIFY(taps.inputs.isEmpty());
        QVERIFY(taps.live.isEmpty()); // em silêncio, não na mixagem
        QCOMPARE(outputs->playing().size(), 1);
        outputs->resumeSolo();
        QCOMPARE(taps.inputs, (QList<InputId>{7}));
    }

    void reopenKeepsSoloTap()
    {
        auto outputs = makeOutputs();
        outputs->apply({phones()});
        outputs->setSolo(phones(), 7);
        outputs->reopen({phones().device});
        QCOMPARE(taps.inputs, (QList<InputId>{7}));
        QCOMPARE(outputs->playing().size(), 1);
    }

    void inputWithoutSourceLeavesRouteSilent()
    {
        taps.inputsHaveSound = false;
        auto outputs = makeOutputs();
        outputs->apply({phones()});
        outputs->setSolo(phones(), 7);
        QVERIFY(taps.inputs.isEmpty());
        QVERIFY(taps.live.isEmpty());
        QCOMPARE(outputs->playing().size(), 1);
        QVERIFY(outputs->silent().isEmpty()); // a porta continua aberta: só não há som
    }

    // --- Mixagens em dispositivos ---

    void applyOpensEachRouteWithItsTap()
    {
        auto outputs = makeOutputs();
        outputs->apply({{1, QStringLiteral("usb-1-2")}, {0, QStringLiteral("usb-3-4")}});
        QCOMPARE(outputs->playing().size(), 2);
        QCOMPARE(taps.live, (QList<int>{1, 0}));
        QCOMPARE(devices.playing, (QStringList{QStringLiteral("usb-1-2"), QStringLiteral("usb-3-4")}));
    }

    void unchangedRouteKeepsPlayingWithoutReopen()
    {
        auto outputs = makeOutputs();
        outputs->apply({{1, QStringLiteral("usb-1-2")}});
        const int opens = devices.opens;
        outputs->apply({{1, QStringLiteral("usb-1-2")}, {3, QStringLiteral("usb-3-4")}});
        QCOMPARE(devices.opens, opens + 1); // só a nova
        QCOMPARE(devices.closes, 0);
    }

    void changingDeviceClosesOldAndOpensNew()
    {
        auto outputs = makeOutputs();
        outputs->apply({{3, QStringLiteral("usb-1-2")}});
        outputs->apply({{3, QStringLiteral("usb-3-4")}});
        QCOMPARE(devices.playing, (QStringList{QStringLiteral("usb-3-4")}));
        QCOMPARE(taps.live, (QList<int>{3}));
        outputs->apply({});
        QVERIFY(devices.playing.isEmpty());
        QVERIFY(taps.live.isEmpty()); // a captura sai junto: a libobs para de escrever no anel
    }

    void missingDeviceStaysSilentUntilItComesBack()
    {
        devices.present.remove(QStringLiteral("usb-3-4"));
        auto outputs = makeOutputs();
        outputs->apply({{2, QStringLiteral("usb-3-4")}});
        QVERIFY(outputs->playing().isEmpty());
        QCOMPARE(outputs->routes().size(), 1); // a rota fica esperando

        devices.present.insert(QStringLiteral("usb-3-4"));
        outputs->reopen({QStringLiteral("usb-3-4")});
        QCOMPARE(outputs->playing(), (QList<AudioOutputRoute>{{2, QStringLiteral("usb-3-4")}}));
    }

    void deviceThatDropsIsReopened()
    {
        auto outputs = makeOutputs();
        outputs->apply({{0, QStringLiteral("usb-1-2")}});
        devices.present.remove(QStringLiteral("usb-1-2")); // caiu depois de aberto
        QVERIFY(outputs->playing().isEmpty());
        QCOMPARE(outputs->silent(), (QList<AudioOutputRoute>{{0, QStringLiteral("usb-1-2")}}));
        devices.present.insert(QStringLiteral("usb-1-2"));
        outputs->reopen({QStringLiteral("usb-1-2")});
        QCOMPARE(outputs->playing().size(), 1);
        QVERIFY(outputs->silent().isEmpty());
        QCOMPARE(devices.playing.size(), 1); // fechou a antiga antes de abrir de novo
    }

    // O fone USB que sai e volta não corta o bus que toca em outra interface.
    void reopenTouchesOnlyTheGivenDevices()
    {
        auto outputs = makeOutputs();
        outputs->apply({{1, QStringLiteral("usb-1-2")}, {0, QStringLiteral("usb-3-4")}});
        const int opens = devices.opens;
        const int closes = devices.closes;
        outputs->reopen({QStringLiteral("usb-3-4")});
        QCOMPARE(devices.opens, opens + 1);
        QCOMPARE(devices.closes, closes + 1);
        QCOMPARE(outputs->playing().size(), 2);
        outputs->reopen({});
        QCOMPARE(devices.opens, opens + 1);
    }

    // --- Leitor do anel (lado da placa) ---

    void readerWaitsForTargetThenPlays()
    {
        AudioRing ring(AudioMixOutputs::RingFrames);
        AudioRingReader reader(ring);
        const std::vector<float> samples = ramp(1000, 1);
        ring.write(samples.data(), samples.data(), 1000);
        float out[2 * 256] = {};
        reader.read(out, 256);
        QCOMPARE(out[0], 0.0f); // abaixo do alvo: silêncio, nada consumido
        QCOMPARE(ring.available(), 1000);
        ring.write(samples.data(), samples.data(), 1000);
        reader.read(out, 256);
        QCOMPARE(out[0], 1.0f);
        QCOMPARE(ring.available(), 2000 - 256);
    }

    void readerUnderrunPlaysSilenceAndRefills()
    {
        AudioRing ring(AudioMixOutputs::RingFrames);
        AudioRingReader reader(ring);
        const std::vector<float> samples = ramp(1800, 1);
        ring.write(samples.data(), samples.data(), 1800);
        std::vector<float> out(2 * 512, -1.0f);
        for (int block = 0; block < 3; ++block)
            reader.read(out.data(), 512);
        QCOMPARE(ring.available(), 1800 - 3 * 512);
        reader.read(out.data(), 512); // o motor parou: sobra menos que um bloco
        QCOMPARE(out[2 * 263], 1800.0f);
        QCOMPARE(out[2 * 264], 0.0f); // o resto do bloco é silêncio
        QCOMPARE(reader.underruns(), quint64(1));
        ring.write(samples.data(), samples.data(), 1000);
        reader.read(out.data(), 512);
        QCOMPARE(out[0], 0.0f); // espera juntar o alvo de novo
        QCOMPARE(ring.available(), 1000);
    }

    // Anel acima da faixa: o bloco consome um quadro a mais, esticado; nada some de repente.
    void readerStretchKeepsEndpoints()
    {
        AudioRing ring(AudioMixOutputs::RingFrames);
        AudioRingReader reader(ring);
        const std::vector<float> samples = ramp(3000, 0);
        ring.write(samples.data(), samples.data(), 3000);
        std::vector<float> out(2 * 100);
        for (int block = 0; block < 4; ++block)
            reader.read(out.data(), 100); // a média do nível passa da faixa
        const int before = ring.available();
        const float first = ring.peek(0)[0];
        reader.read(out.data(), 100);
        QCOMPARE(before - ring.available(), 101);
        QCOMPARE(out[0], first);
        QCOMPARE(out[2 * 99], first + 100.0f);
        for (int frame = 1; frame < 100; ++frame)
            QVERIFY(out[2 * frame] > out[2 * (frame - 1)]);
    }

    // A placa (USB) e o computador com relógios diferentes, ±200 ppm, por 10 minutos: o motor
    // escreve 1024 quadros por tick e a placa lê em blocos. Sem compensação o anel enche
    // (descarta) ou esvazia (silêncio); com o leitor, nenhum dos dois depois de começar.
    void readerAbsorbsClockDrift_data()
    {
        QTest::addColumn<double>("ppm");
        QTest::addColumn<int>("block");
        QTest::newRow("placa mais lenta, blocos de 512") << -200.0 << 512;
        QTest::newRow("placa mais rápida, blocos de 512") << 200.0 << 512;
        QTest::newRow("placa mais lenta, blocos de 256") << -200.0 << 256;
        QTest::newRow("placa mais rápida, blocos de 1024") << 200.0 << 1024;
    }

    void readerAbsorbsClockDrift()
    {
        QFETCH(double, ppm);
        QFETCH(int, block);
        constexpr int Tick = 1024;
        constexpr double Seconds = 600.0;
        AudioRing ring(AudioMixOutputs::RingFrames);
        AudioRingReader reader(ring);
        const std::vector<float> tick(Tick, 0.25f);
        std::vector<float> out(2 * std::size_t(block));
        const double writeEvery = double(Tick) / DefaultAudioSampleRate;
        const double readEvery = double(block) / (DefaultAudioSampleRate * (1.0 + ppm * 1e-6));
        double nextWrite = 0.0;
        double nextRead = 0.0;
        while (nextWrite < Seconds || nextRead < Seconds) {
            if (nextWrite <= nextRead) {
                ring.write(tick.data(), tick.data(), Tick);
                nextWrite += writeEvery;
            } else {
                reader.read(out.data(), block);
                nextRead += readEvery;
            }
        }
        QCOMPARE(ring.droppedFrames(), quint64(0));
        QCOMPARE(reader.underruns(), quint64(0));
        QVERIFY(reader.adjustments() > 0);
        QVERIFY(qAbs(ring.available() - AudioRingReader::TargetFrames) < AudioRingReader::TargetFrames);
    }
};

QTEST_GUILESS_MAIN(TestAudioOutputs)
#include "tst_audiooutputs.moc"

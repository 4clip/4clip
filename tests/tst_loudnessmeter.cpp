#include "LoudnessMeter.h"

#include <QTest>

#include <cmath>
#include <numbers>
#include <vector>

using namespace fourclip;

namespace {

constexpr double SampleRate = 48000.0;
constexpr double ToneFrequency = 997.0;
constexpr double ReferenceDbfs = -23.0;
constexpr double Tolerance = 0.1;

// Seno igual nos dois canais, com pico em `dbfs`, durante `seconds`.
void feedSine(LoudnessMeter &meter, double dbfs, double seconds)
{
    const double amplitude = std::pow(10.0, dbfs / 20.0);
    const auto frames = static_cast<std::size_t>(SampleRate * seconds);
    std::vector<float> samples(frames);
    const double step = 2.0 * std::numbers::pi * ToneFrequency / SampleRate;
    for (std::size_t i = 0; i < frames; ++i)
        samples[i] = static_cast<float>(amplitude * std::sin(step * static_cast<double>(i)));
    meter.addStereo(samples.data(), samples.data(), frames);
}

} // namespace

class TestLoudnessMeter : public QObject
{
    Q_OBJECT

private slots:
    void referenceSineReadsMinus23()
    {
        LoudnessMeter meter(SampleRate);
        feedSine(meter, ReferenceDbfs, 4.0);
        QVERIFY2(std::abs(meter.momentaryLufs() - ReferenceDbfs) <= Tolerance,
                 qPrintable(QString::number(meter.momentaryLufs())));
        QVERIFY2(std::abs(meter.shortTermLufs() - ReferenceDbfs) <= Tolerance,
                 qPrintable(QString::number(meter.shortTermLufs())));
    }

    void silenceIsBelowTheAbsoluteGate()
    {
        LoudnessMeter meter(SampleRate);
        std::vector<float> zeros(static_cast<std::size_t>(SampleRate));
        meter.addStereo(zeros.data(), zeros.data(), zeros.size());
        QVERIFY(meter.momentaryLufs() < -70.0);
        QVERIFY(meter.shortTermLufs() < -70.0);
    }

    void nothingMeasuredYetIsSilence()
    {
        LoudnessMeter meter(SampleRate);
        QCOMPARE(meter.completedBlocks(), std::size_t(0));
        QVERIFY(meter.shortTermLufs() < -70.0);
    }

    void doublingTheAmplitudeAddsSixDb()
    {
        LoudnessMeter quiet(SampleRate);
        LoudnessMeter loud(SampleRate);
        feedSine(quiet, -30.0, 4.0);
        feedSine(loud, -30.0 + 20.0 * std::log10(2.0), 4.0);
        QVERIFY(std::abs(loud.shortTermLufs() - quiet.shortTermLufs() - 6.02) <= Tolerance);
    }

    void countsBlocksOf100Ms()
    {
        LoudnessMeter meter(SampleRate);
        feedSine(meter, ReferenceDbfs, 1.0);
        QCOMPARE(meter.completedBlocks(), std::size_t(10));
        meter.reset();
        QCOMPARE(meter.completedBlocks(), std::size_t(0));
    }

    void momentaryFollowsTheLast400Ms()
    {
        LoudnessMeter meter(SampleRate);
        feedSine(meter, -40.0, 3.0);
        feedSine(meter, -20.0, 0.5);
        QVERIFY(std::abs(meter.momentaryLufs() + 20.0) <= Tolerance);
        QVERIFY(meter.shortTermLufs() < -25.0); // a janela de 3 s ainda tem o trecho baixo
    }
};

QTEST_GUILESS_MAIN(TestLoudnessMeter)
#include "tst_loudnessmeter.moc"

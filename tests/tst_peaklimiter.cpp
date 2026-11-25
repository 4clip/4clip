#include "PeakLimiter.h"

#include <QTest>

#include <algorithm>
#include <cmath>
#include <limits>
#include <numbers>
#include <vector>

using namespace fourclip;

namespace {

constexpr int SampleRate = 48000;
constexpr double ToneFrequency = 997.0;
constexpr int BlockFrames = 1024;

double dbToLinear(double db)
{
    return std::pow(10.0, db / 20.0);
}

// Seno com pico em `dbfs`, `frames` amostras a partir da amostra `offset`.
std::vector<float> sine(double dbfs, int frames, int offset = 0)
{
    const double amplitude = dbToLinear(dbfs);
    const double step = 2.0 * std::numbers::pi * ToneFrequency / SampleRate;
    std::vector<float> samples(static_cast<std::size_t>(frames));
    for (int i = 0; i < frames; ++i)
        samples[std::size_t(i)] = float(amplitude * std::sin(step * double(i + offset)));
    return samples;
}

// Processa em blocos como a thread do Master (1024 quadros).
void processInBlocks(PeakLimiter &limiter, std::vector<float> &left, std::vector<float> &right)
{
    for (std::size_t start = 0; start < left.size(); start += BlockFrames) {
        const int frames = int(std::min<std::size_t>(BlockFrames, left.size() - start));
        limiter.process(left.data() + start, right.data() + start, frames);
    }
}

float peak(const std::vector<float> &samples, std::size_t from = 0)
{
    float result = 0.0f;
    for (std::size_t i = from; i < samples.size(); ++i)
        result = std::max(result, std::fabs(samples[i]));
    return result;
}

} // namespace

// Limiter de pico do Master do 4clip (PeakLimiter): o teto vale, o estéreo fica ligado e a linha
// de atraso nunca some (ligar e desligar sem estalo).
class TestPeakLimiter : public QObject
{
    Q_OBJECT

private slots:
    void sineAboveCeilingNeverExceedsIt()
    {
        PeakLimiter limiter(SampleRate);
        limiter.setEnabled(true);
        limiter.setCeilingDb(-1.0);
        std::vector<float> left = sine(12.0, SampleRate);
        std::vector<float> right = left;
        processInBlocks(limiter, left, right);

        const auto ceiling = float(dbToLinear(-1.0));
        QVERIFY2(peak(left) <= ceiling, qPrintable(QString::number(double(peak(left)))));
        QVERIFY(peak(right) <= ceiling);
        QVERIFY2(peak(left, SampleRate / 2) > ceiling * 0.9f, "o limiter calou o som em vez de segurar o pico");
        QVERIFY(limiter.gainReductionDb() < -10.0);
    }

    void signalBelowCeilingPassesUnchanged()
    {
        PeakLimiter limiter(SampleRate);
        limiter.setEnabled(true);
        limiter.setCeilingDb(-1.0);
        const std::vector<float> original = sine(-12.0, SampleRate / 4);
        std::vector<float> left = original;
        std::vector<float> right = original;
        processInBlocks(limiter, left, right);

        const int delay = limiter.lookaheadFrames();
        QCOMPARE(delay, 96); // 2 ms a 48 kHz
        for (int i = 0; i < delay; ++i)
            QCOMPARE(left[std::size_t(i)], 0.0f);
        for (std::size_t i = std::size_t(delay); i < original.size(); ++i)
            QCOMPARE(left[i], original[i - std::size_t(delay)]);
    }

    void disabledPassesSignalDelayed()
    {
        PeakLimiter limiter(SampleRate);
        const std::vector<float> original = sine(6.0, SampleRate / 4);
        std::vector<float> left = original;
        std::vector<float> right = original;
        processInBlocks(limiter, left, right);

        QVERIFY2(peak(left) > 1.5f, "desligado, o limiter cortou o som");
        const auto delay = std::size_t(limiter.lookaheadFrames());
        for (std::size_t i = delay; i < original.size(); ++i)
            QCOMPARE(left[i], original[i - delay]);
    }

    // Um pico só na esquerda baixa a direita junto: a imagem estéreo não anda.
    void stereoLinkedKeepsImage()
    {
        PeakLimiter limiter(SampleRate);
        limiter.setEnabled(true);
        limiter.setCeilingDb(-6.0);
        std::vector<float> left = sine(6.0, SampleRate / 4);
        std::vector<float> right = sine(-12.0, SampleRate / 4);
        const std::vector<float> rightOriginal = right;
        processInBlocks(limiter, left, right);

        const auto delay = std::size_t(limiter.lookaheadFrames());
        const std::size_t middle = left.size() / 2;
        QVERIFY(peak(left) <= float(dbToLinear(-6.0)));
        QVERIFY2(peak(right, middle) < peak(rightOriginal, middle - delay) * 0.5f, "a direita não acompanhou o ganho");
    }

    void gainRecoversAfterRelease()
    {
        PeakLimiter limiter(SampleRate);
        limiter.setEnabled(true);
        limiter.setCeilingDb(-1.0);
        std::vector<float> loud = sine(12.0, SampleRate / 10);
        std::vector<float> loudRight = loud;
        processInBlocks(limiter, loud, loudRight);
        QVERIFY(limiter.gainReductionDb() < -10.0);

        const int releaseFrames = int(5 * PeakLimiter::ReleaseMs * SampleRate / 1000.0);
        std::vector<float> quiet = sine(-20.0, releaseFrames);
        std::vector<float> quietRight = quiet;
        processInBlocks(limiter, quiet, quietRight);
        QVERIFY2(limiter.gainReductionDb() > -0.1, qPrintable(QString::number(limiter.gainReductionDb())));
    }

    void ceilingChangeAppliesLive()
    {
        PeakLimiter limiter(SampleRate);
        limiter.setEnabled(true);
        limiter.setCeilingDb(-1.0);
        std::vector<float> first = sine(6.0, SampleRate / 4);
        std::vector<float> firstRight = first;
        processInBlocks(limiter, first, firstRight);

        limiter.setCeilingDb(-6.0);
        QCOMPARE(limiter.ceilingDb(), -6.0);
        std::vector<float> second = sine(6.0, SampleRate / 4, SampleRate / 4);
        std::vector<float> secondRight = second;
        processInBlocks(limiter, second, secondRight);
        QVERIFY(peak(second) <= float(dbToLinear(-6.0)));

        limiter.setCeilingDb(-40.0); // fora da faixa: fica no limite
        QCOMPARE(limiter.ceilingDb(), PeakLimiter::MinCeilingDb);
        limiter.setCeilingDb(3.0);
        QCOMPARE(limiter.ceilingDb(), PeakLimiter::MaxCeilingDb);
    }

    void nanBecomesSilence()
    {
        PeakLimiter limiter(SampleRate);
        limiter.setEnabled(true);
        std::vector<float> left(std::size_t(BlockFrames), std::numeric_limits<float>::quiet_NaN());
        std::vector<float> right(std::size_t(BlockFrames), std::numeric_limits<float>::infinity());
        processInBlocks(limiter, left, right);
        std::vector<float> nextLeft(std::size_t(BlockFrames), 0.0f);
        std::vector<float> nextRight(std::size_t(BlockFrames), 0.0f);
        processInBlocks(limiter, nextLeft, nextRight); // o que estava na linha de atraso sai aqui
        for (std::size_t i = 0; i < left.size(); ++i) {
            QCOMPARE(left[i], 0.0f);
            QCOMPARE(right[i], 0.0f);
            QCOMPARE(nextLeft[i], 0.0f);
            QCOMPARE(nextRight[i], 0.0f);
        }
    }

    // Ligar e desligar com som acima do teto: o maior salto entre amostras vizinhas fica perto do
    // salto natural do seno (sem degrau de ganho nem pulo de tempo).
    void noClickWhenToggling()
    {
        PeakLimiter limiter(SampleRate);
        limiter.setCeilingDb(-6.0);
        const int frames = SampleRate / 2;
        std::vector<float> left = sine(0.0, frames);
        std::vector<float> right = left;
        for (int start = 0; start < frames; start += BlockFrames) {
            limiter.setEnabled((start / BlockFrames) % 8 >= 4); // troca a cada 4 blocos
            const int count = std::min(BlockFrames, frames - start);
            limiter.process(left.data() + start, right.data() + start, count);
        }
        const double naturalStep = 2.0 * std::numbers::pi * ToneFrequency / SampleRate; // pico 1,0
        float biggestStep = 0.0f;
        for (std::size_t i = 1; i < left.size(); ++i)
            biggestStep = std::max(biggestStep, std::fabs(left[i] - left[i - 1]));
        QVERIFY2(biggestStep < float(naturalStep * 1.5), qPrintable(QString::number(double(biggestStep))));
    }

    void resetClearsDelayAndGain()
    {
        PeakLimiter limiter(SampleRate);
        limiter.setEnabled(true);
        std::vector<float> left = sine(12.0, SampleRate / 10);
        std::vector<float> right = left;
        processInBlocks(limiter, left, right);
        limiter.reset();
        QCOMPARE(limiter.gainReductionDb(), 0.0);
        std::vector<float> silence(std::size_t(BlockFrames), 0.0f);
        std::vector<float> silenceRight = silence;
        processInBlocks(limiter, silence, silenceRight);
        QCOMPARE(peak(silence), 0.0f);
    }
};

QTEST_GUILESS_MAIN(TestPeakLimiter)
#include "tst_peaklimiter.moc"

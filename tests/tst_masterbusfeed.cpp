#include "MasterBusFeed.h"

#include <QTest>

#include <array>
#include <cstdint>

using namespace fourclip;

namespace {

constexpr int SampleRate = 48000;
constexpr int Frames = MasterBusFeed::BlockFrames;
constexpr std::uint64_t BlockNs = std::uint64_t(Frames) * 1000000000ULL / SampleRate;
constexpr std::uint64_t StartNs = 5000000000ULL;

using Channel = std::array<float, Frames>;

// Bloco número `n` da libobs: todas as amostras valem n (esquerda) e -n (direita).
void pushBlock(MasterBusFeed &feed, int n)
{
    Channel left;
    Channel right;
    left.fill(float(n));
    right.fill(-float(n));
    QVERIFY(feed.push(StartNs + std::uint64_t(n) * BlockNs, left.data(), right.data(), Frames));
}

struct Pulled
{
    bool ok = false;
    std::uint64_t timestamp = 0;
    float left = 0.0f; // primeira amostra de cada canal
    float right = 0.0f;
};

Pulled pullBlock(MasterBusFeed &feed)
{
    Channel left;
    Channel right;
    left.fill(99.0f);
    right.fill(99.0f);
    Pulled pulled;
    pulled.ok = feed.pull(&pulled.timestamp, left.data(), right.data());
    pulled.left = left.front();
    pulled.right = right.back();
    return pulled;
}

} // namespace

// Ponte entre a thread de áudio da libobs e a do Master do 4clip: sempre um bloco por ciclo, em
// ordem, com os timestamps da libobs; silêncio e dívida quando a libobs atrasa.
class TestMasterBusFeed : public QObject
{
    Q_OBJECT

private slots:
    void nothingBeforeFirstBlock()
    {
        MasterBusFeed feed(SampleRate);
        QVERIFY(!pullBlock(feed).ok);
        QCOMPARE(feed.underruns(), std::uint64_t(0));
    }

    void waitsForPrefill()
    {
        MasterBusFeed feed(SampleRate);
        pushBlock(feed, 0);
        QVERIFY(!pullBlock(feed).ok);
        pushBlock(feed, 1);
        const Pulled first = pullBlock(feed);
        QVERIFY(first.ok);
        QCOMPARE(first.timestamp, StartNs);
        QCOMPARE(first.left, 0.0f);
    }

    void blocksComeOutInOrderWithTimestamps()
    {
        MasterBusFeed feed(SampleRate);
        for (int n = 0; n < 5; ++n)
            pushBlock(feed, n);
        for (int n = 0; n < 5; ++n) {
            const Pulled pulled = pullBlock(feed);
            QVERIFY(pulled.ok);
            QCOMPARE(pulled.timestamp, StartNs + std::uint64_t(n) * BlockNs);
            QCOMPARE(pulled.left, float(n));
            QCOMPARE(pulled.right, -float(n));
        }
        QCOMPARE(feed.underruns(), std::uint64_t(0));
        QCOMPARE(feed.dropped(), std::uint64_t(0));
    }

    // Sem bloco na hora: silêncio com o timestamp seguinte, nunca um buraco.
    void underrunGivesSilenceWithContinuousTimestamp()
    {
        MasterBusFeed feed(SampleRate);
        pushBlock(feed, 0);
        pushBlock(feed, 1);
        QVERIFY(pullBlock(feed).ok);
        QVERIFY(pullBlock(feed).ok);

        const Pulled silent = pullBlock(feed);
        QVERIFY(silent.ok);
        QCOMPARE(silent.timestamp, StartNs + 2 * BlockNs);
        QCOMPARE(silent.left, 0.0f);
        QCOMPARE(silent.right, 0.0f);
        QCOMPARE(feed.underruns(), std::uint64_t(1));
    }

    // O bloco que chega atrasado sai no lugar dele (já foi silêncio) e é descartado: o seguinte
    // vem na posição certa e a contagem de blocos continua exata.
    void debtIsRepaidWhenLateBlocksArrive()
    {
        MasterBusFeed feed(SampleRate);
        pushBlock(feed, 0);
        pushBlock(feed, 1);
        int pulledBlocks = 0;
        for (; pulledBlocks < 2; ++pulledBlocks)
            QVERIFY(pullBlock(feed).ok);
        for (; pulledBlocks < 4; ++pulledBlocks) // blocos 2 e 3 atrasam
            QCOMPARE(pullBlock(feed).left, 0.0f);
        QCOMPARE(feed.underruns(), std::uint64_t(2));

        for (int n = 2; n < 6; ++n)
            pushBlock(feed, n);
        const Pulled next = pullBlock(feed);
        ++pulledBlocks;
        QCOMPARE(next.left, 4.0f);
        QCOMPARE(next.timestamp, StartNs + 4 * BlockNs);
        QCOMPARE(pullBlock(feed).left, 5.0f);
        ++pulledBlocks;
        QCOMPARE(pulledBlocks, 6); // seis ciclos, seis blocos: 0, 1, silêncio, silêncio, 4, 5
    }

    // Só um bloco atrasado na fila: ele toca (atrasado, com o timestamp da saída), em vez de pagar
    // a dívida e deixar a saída vazia de novo. A dívida espera blocos de sobra.
    void lateBlockPlaysWhenNothingElseIsQueued()
    {
        MasterBusFeed feed(SampleRate);
        pushBlock(feed, 0);
        pushBlock(feed, 1);
        QVERIFY(pullBlock(feed).ok);
        QVERIFY(pullBlock(feed).ok);
        QVERIFY(pullBlock(feed).ok); // silêncio no lugar do 2
        QVERIFY(pullBlock(feed).ok); // silêncio no lugar do 3
        pushBlock(feed, 2);
        const Pulled late = pullBlock(feed);
        QCOMPARE(late.left, 2.0f);
        QCOMPARE(late.timestamp, StartNs + 4 * BlockNs);
        for (int n = 3; n < 7; ++n)
            pushBlock(feed, n);
        QCOMPARE(pullBlock(feed).left, 5.0f); // o 3 e o 4 sobram e pagam as duas dívidas
        QCOMPARE(pullBlock(feed).left, 6.0f);
    }

    // A libobs sempre um pouco atrás do audio_t (cada bloco chega logo depois do pedido): depois
    // de um silêncio, o som volta. Antes, cada bloco pagava a dívida e o Master ficava mudo.
    void producerJustBehindStillPlays()
    {
        MasterBusFeed feed(SampleRate);
        pushBlock(feed, 0);
        pushBlock(feed, 1);
        QVERIFY(pullBlock(feed).ok);
        QVERIFY(pullBlock(feed).ok);
        QCOMPARE(pullBlock(feed).left, 0.0f); // silêncio: o 2 atrasou
        constexpr int Cycles = 20;
        std::uint64_t lastTimestamp = StartNs + 2 * BlockNs;
        for (int n = 2; n < 2 + Cycles; ++n) {
            pushBlock(feed, n);
            const Pulled pulled = pullBlock(feed);
            QCOMPARE(pulled.left, float(n));
            QCOMPARE(pulled.timestamp, lastTimestamp + BlockNs); // contínuo, sem voltar
            lastTimestamp = pulled.timestamp;
        }
        QCOMPARE(feed.underruns(), std::uint64_t(1));
    }

    // A fila nunca descarta blocos guardados (adiantaria o som): cheia, recusa o novo e conta.
    void fullQueueDropsNewAndCounts()
    {
        MasterBusFeed feed(SampleRate);
        for (int n = 0; n < MasterBusFeed::Capacity; ++n)
            pushBlock(feed, n);
        Channel samples{};
        QVERIFY(!feed.push(StartNs, samples.data(), samples.data(), Frames));
        QCOMPARE(feed.dropped(), std::uint64_t(1));
        for (int n = 0; n < MasterBusFeed::Capacity; ++n)
            QCOMPARE(pullBlock(feed).left, float(n));
    }

    void wrongSizeIsDropped()
    {
        MasterBusFeed feed(SampleRate);
        Channel samples{};
        QVERIFY(!feed.push(StartNs, samples.data(), samples.data(), Frames / 2));
        QCOMPARE(feed.dropped(), std::uint64_t(1));
    }

    void missingChannelIsSilence()
    {
        MasterBusFeed feed(SampleRate);
        Channel left;
        left.fill(0.5f);
        QVERIFY(feed.push(StartNs, left.data(), nullptr, Frames));
        QVERIFY(feed.push(StartNs + BlockNs, left.data(), nullptr, Frames));
        const Pulled pulled = pullBlock(feed);
        QCOMPARE(pulled.left, 0.5f);
        QCOMPARE(pulled.right, 0.0f);
    }
};

QTEST_GUILESS_MAIN(TestMasterBusFeed)
#include "tst_masterbusfeed.moc"

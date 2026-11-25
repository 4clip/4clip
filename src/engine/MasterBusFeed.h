#pragma once

#include <array>
#include <atomic>
#include <cstdint>
#include <vector>

namespace fourclip {

// Ponte entre duas threads de áudio no mesmo relógio: a da libobs (push, a soma da mixagem 0 em
// blocos de BlockFrames) e a do audio_t do Master do 4clip (pull, um bloco por ciclo). Fila de um
// produtor e um consumidor, pré-alocada, sem trava e sem alocar depois do construtor.
//
// O encoder de áudio da libobs conta amostras para o tempo de cada pacote (o timestamp só vale
// para o primeiro): a saída precisa ter exatamente um bloco por ciclo, sem buracos e sem pulos.
// Por isso, sem bloco na hora (a libobs atrasou), sai um bloco de silêncio com o timestamp
// seguinte e fica uma dívida: o bloco atrasado, quando chegar, é descartado no lugar do
// silêncio. Assim cada posição da saída continua sendo a do mesmo bloco da libobs, e o som segue
// alinhado com o vídeo. Nunca descarta blocos guardados por excesso: isso adiantaria o som.
class MasterBusFeed
{
public:
    // Quadros por bloco: o AUDIO_OUTPUT_FRAMES da libobs (ObsMasterBus confere).
    static constexpr int BlockFrames = 1024;
    // Blocos guardados no máximo (~340 ms a 48 kHz). Cheia só se o audio_t travar.
    static constexpr int Capacity = 16;
    // Blocos esperados antes da primeira saída: folga para a diferença de fase entre as threads.
    static constexpr int PrefillBlocks = 2;

    explicit MasterBusFeed(int sampleRate);
    MasterBusFeed(const MasterBusFeed &) = delete;
    MasterBusFeed &operator=(const MasterBusFeed &) = delete;

    // Thread da libobs. false (e conta em dropped) com a fila cheia ou um bloco de outro tamanho.
    // Canal nulo vira silêncio.
    bool push(std::uint64_t timestampNs, const float *left, const float *right, int frames);
    // Thread do audio_t: escreve BlockFrames quadros em cada canal. false só antes da primeira
    // saída (PrefillBlocks ainda não chegaram); depois sempre true, com silêncio se faltar bloco.
    bool pull(std::uint64_t *timestampNs, float *left, float *right);

    // Blocos de silêncio entregues por falta de bloco e blocos descartados na entrada.
    std::uint64_t underruns() const { return m_underruns.load(std::memory_order_relaxed); }
    std::uint64_t dropped() const { return m_dropped.load(std::memory_order_relaxed); }

private:
    struct Block
    {
        std::uint64_t timestamp = 0;
        std::array<float, BlockFrames> left{};
        std::array<float, BlockFrames> right{};
    };

    void repayDebt(std::uint64_t &read, std::uint64_t written);
    void silence(std::uint64_t *timestampNs, float *left, float *right);

    std::vector<Block> m_blocks;
    std::uint64_t m_blockNs;
    std::atomic<std::uint64_t> m_written{0}; // só push escreve
    std::atomic<std::uint64_t> m_read{0};    // só pull escreve
    std::atomic<std::uint64_t> m_underruns{0};
    std::atomic<std::uint64_t> m_dropped{0};

    // Só a thread do pull.
    bool m_started = false;
    std::uint64_t m_lastTimestamp = 0;
    std::uint64_t m_debt = 0;
};

} // namespace fourclip

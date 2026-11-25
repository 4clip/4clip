#pragma once

#include <array>
#include <cstddef>

namespace fourclip {

// Medidor de loudness estéreo pela EBU R128 / ITU-R BS.1770-4: pré-filtro K, média
// quadrática em blocos de 100 ms e loudness momentânea (400 ms) e curta (3 s), em LUFS.
// Domínio puro, sem Qt nem libobs. Não é thread-safe: use sempre da mesma thread.
class LoudnessMeter
{
public:
    explicit LoudnessMeter(double sampleRate);

    void addStereo(const float *left, const float *right, std::size_t frames);
    void reset();

    // -inf enquanto não há blocos ou em silêncio digital.
    double momentaryLufs() const;
    double shortTermLufs() const;

    // Blocos de 100 ms concluídos desde o início (ou o último reset).
    std::size_t completedBlocks() const { return m_completedBlocks; }

    static constexpr std::size_t MomentaryBlocks = 4; // 400 ms
    static constexpr std::size_t ShortTermBlocks = 30; // 3 s

private:
    // Biquad na forma direta II transposta.
    struct Biquad
    {
        double b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0;
        double z1 = 0, z2 = 0;
        double process(double x);
    };

    struct KWeighting
    {
        Biquad shelf;
        Biquad highPass;
        double process(double x) { return highPass.process(shelf.process(x)); }
    };

    void setupFilters(double sampleRate);
    void finishBlock();
    double loudnessOfLast(std::size_t blocks) const;

    std::array<KWeighting, 2> m_channels;
    std::size_t m_blockFrames = 0;
    std::size_t m_framesInBlock = 0;
    double m_blockSquares = 0; // soma dos quadrados dos dois canais no bloco atual
    std::array<double, ShortTermBlocks> m_blockPower{}; // anel de potências médias por bloco
    std::size_t m_nextBlock = 0;
    std::size_t m_completedBlocks = 0;
};

} // namespace fourclip

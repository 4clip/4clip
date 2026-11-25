#include "LoudnessMeter.h"

#include <algorithm>
#include <cmath>
#include <limits>
#include <numbers>

namespace fourclip {

namespace {

constexpr double BlockSeconds = 0.1;
constexpr double LoudnessOffset = -0.691; // BS.1770: alinha o seno de 997 Hz a 0 dBFS em -3,01 LKFS

// Parâmetros analógicos do pré-filtro K (BS.1770-4), para recalcular os
// coeficientes em qualquer taxa de amostragem (mesma derivação da libebur128).
constexpr double ShelfFrequency = 1681.974450955533;
constexpr double ShelfGainDb = 3.999843853973347;
constexpr double ShelfQ = 0.7071752369554196;
constexpr double ShelfBandExponent = 0.4996667741545416;
constexpr double HighPassFrequency = 38.13547087602444;
constexpr double HighPassQ = 0.5003270373238773;

} // namespace

double LoudnessMeter::Biquad::process(double x)
{
    const double y = b0 * x + z1;
    z1 = b1 * x - a1 * y + z2;
    z2 = b2 * x - a2 * y;
    return y;
}

LoudnessMeter::LoudnessMeter(double sampleRate)
    : m_blockFrames(std::max<std::size_t>(1, static_cast<std::size_t>(std::lround(sampleRate * BlockSeconds))))
{
    setupFilters(sampleRate);
}

void LoudnessMeter::setupFilters(double sampleRate)
{
    const double ks = std::tan(std::numbers::pi * ShelfFrequency / sampleRate);
    const double vh = std::pow(10.0, ShelfGainDb / 20.0);
    const double vb = std::pow(vh, ShelfBandExponent);
    const double shelfA0 = 1.0 + ks / ShelfQ + ks * ks;

    Biquad shelf;
    shelf.b0 = (vh + vb * ks / ShelfQ + ks * ks) / shelfA0;
    shelf.b1 = 2.0 * (ks * ks - vh) / shelfA0;
    shelf.b2 = (vh - vb * ks / ShelfQ + ks * ks) / shelfA0;
    shelf.a1 = 2.0 * (ks * ks - 1.0) / shelfA0;
    shelf.a2 = (1.0 - ks / ShelfQ + ks * ks) / shelfA0;

    const double kh = std::tan(std::numbers::pi * HighPassFrequency / sampleRate);
    const double highPassA0 = 1.0 + kh / HighPassQ + kh * kh;

    Biquad highPass;
    highPass.b0 = 1.0;
    highPass.b1 = -2.0;
    highPass.b2 = 1.0;
    highPass.a1 = 2.0 * (kh * kh - 1.0) / highPassA0;
    highPass.a2 = (1.0 - kh / HighPassQ + kh * kh) / highPassA0;

    for (KWeighting &channel : m_channels)
        channel = KWeighting{shelf, highPass};
}

void LoudnessMeter::addStereo(const float *left, const float *right, std::size_t frames)
{
    for (std::size_t i = 0; i < frames; ++i) {
        const double l = m_channels[0].process(left[i]);
        const double r = m_channels[1].process(right[i]);
        m_blockSquares += l * l + r * r;
        if (++m_framesInBlock == m_blockFrames)
            finishBlock();
    }
}

void LoudnessMeter::finishBlock()
{
    m_blockPower[m_nextBlock] = m_blockSquares / static_cast<double>(m_blockFrames);
    m_nextBlock = (m_nextBlock + 1) % ShortTermBlocks;
    ++m_completedBlocks;
    m_blockSquares = 0;
    m_framesInBlock = 0;
}

void LoudnessMeter::reset()
{
    for (KWeighting &channel : m_channels) {
        channel.shelf.z1 = channel.shelf.z2 = 0;
        channel.highPass.z1 = channel.highPass.z2 = 0;
    }
    m_framesInBlock = 0;
    m_blockSquares = 0;
    m_blockPower.fill(0);
    m_nextBlock = 0;
    m_completedBlocks = 0;
}

double LoudnessMeter::momentaryLufs() const
{
    return loudnessOfLast(MomentaryBlocks);
}

double LoudnessMeter::shortTermLufs() const
{
    return loudnessOfLast(ShortTermBlocks);
}

// Enquanto a janela não enche, mede só os blocos que já existem.
double LoudnessMeter::loudnessOfLast(std::size_t blocks) const
{
    const std::size_t count = std::min(blocks, m_completedBlocks);
    if (count == 0)
        return -std::numeric_limits<double>::infinity();

    double power = 0;
    for (std::size_t i = 1; i <= count; ++i)
        power += m_blockPower[(m_nextBlock + ShortTermBlocks - i) % ShortTermBlocks];
    power /= static_cast<double>(count);

    return power > 0 ? LoudnessOffset + 10.0 * std::log10(power) : -std::numeric_limits<double>::infinity();
}

} // namespace fourclip

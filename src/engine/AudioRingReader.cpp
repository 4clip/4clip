#include "AudioRingReader.h"

#include "AudioRing.h"

#include <algorithm>
#include <cstring>

namespace fourclip {

namespace {

// Peso de cada leitura na média do nível: ~64 blocos (meio segundo com blocos de 512).
constexpr double LevelSmoothing = 1.0 / 64.0;
// Um tick da libobs: acima de capacidade - isso, a próxima escrita já descartaria áudio.
constexpr int EngineTickFrames = 1024;

void silence(float *interleaved, int frames)
{
    if (frames > 0)
        std::memset(interleaved, 0, std::size_t(frames) * AudioRing::Channels * sizeof(float));
}

} // namespace

AudioRingReader::AudioRingReader(AudioRing &ring, int targetFrames)
    : m_ring(ring)
    , m_target(std::max(targetFrames, 1))
{
}

void AudioRingReader::read(float *interleaved, int frames)
{
    if (!interleaved || frames <= 0)
        return;
    const int available = m_ring.available();
    if (!primed(available, frames)) {
        silence(interleaved, frames);
        return;
    }
    if (available < frames) {
        readUnderrun(interleaved, frames, available);
        return;
    }
    const int consume = sourceFrames(frames, available, targetFor(frames));
    if (consume == frames)
        m_ring.read(interleaved, frames);
    else
        stretch(interleaved, frames, consume);
}

// O nível oscila (tick + bloco) / 2 em volta da média; o vale precisa guardar um bloco inteiro
// e mais a tolerância. Placa com blocos grandes pede um alvo maior.
int AudioRingReader::targetFor(int frames) const
{
    const int needed = (EngineTickFrames + 3 * frames) / 2 + 2 * ToleranceFrames;
    return std::min(std::max(m_target, needed), m_ring.capacity() - EngineTickFrames);
}

bool AudioRingReader::primed(int available, int frames)
{
    if (!m_primed && available >= targetFor(frames)) {
        m_primed = true;
        m_level = available;
    }
    return m_primed;
}

void AudioRingReader::readUnderrun(float *interleaved, int frames, int available)
{
    const int read = m_ring.read(interleaved, available);
    silence(interleaved + std::size_t(read) * AudioRing::Channels, frames - read);
    m_primed = false;
    ++m_underruns;
}

// Quantos quadros do anel este bloco consome: o bloco, ou um a mais (anel enchendo) ou a
// menos (esvaziando). Se a média chega perto do cheio (a placa travou e o motor já descarta),
// pula direto para o alvo: um corte só, em vez de descartes seguidos.
int AudioRingReader::sourceFrames(int frames, int available, int target)
{
    m_level += (available - m_level) * LevelSmoothing;
    if (m_level > m_ring.capacity() - EngineTickFrames && available - target >= frames) {
        m_ring.skip(available - target - frames);
        m_level = target;
        return frames;
    }
    if (frames < 2)
        return frames;
    if (m_level > target + ToleranceFrames && available > frames) {
        ++m_adjustments;
        return frames + 1;
    }
    if (m_level < target - ToleranceFrames) {
        ++m_adjustments;
        return frames - 1;
    }
    return frames;
}

// `consume` quadros do anel viram `frames` quadros na saída; o primeiro e o último coincidem.
void AudioRingReader::stretch(float *interleaved, int frames, int consume)
{
    const double step = double(consume - 1) / double(frames - 1);
    for (int frame = 0; frame < frames; ++frame) {
        const double position = frame * step;
        const int before = int(position);
        const int after = std::min(before + 1, consume - 1);
        const float weight = float(position - before);
        const float *a = m_ring.peek(before);
        const float *b = m_ring.peek(after);
        for (int channel = 0; channel < AudioRing::Channels; ++channel)
            interleaved[frame * AudioRing::Channels + channel] = a[channel] + (b[channel] - a[channel]) * weight;
    }
    m_ring.skip(consume);
}

} // namespace fourclip

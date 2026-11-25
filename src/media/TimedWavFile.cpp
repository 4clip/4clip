#include "TimedWavFile.h"

namespace fourclip {

namespace {

constexpr int RingSeconds = 2;      // folga do anel se a thread do Qt atrasar
constexpr int BlockFrames = 1024;   // quadros por leitura do anel
constexpr int GapToleranceMs = 250; // atraso abaixo disso não vira silêncio
constexpr int DrainsPerHeader = 10; // cabeçalho reescrito a cada ~1 s (drain a cada 100 ms)
constexpr int MillisecondsPerSecond = 1000;

} // namespace

TimedWavFile::TimedWavFile(int sampleRate, quint64 startNs)
    : m_sampleRate(sampleRate)
    , m_ring(RingSeconds * sampleRate)
    , m_timeline(sampleRate, startNs, quint64(sampleRate) * GapToleranceMs / MillisecondsPerSecond)
    , m_block(std::size_t(BlockFrames) * AudioRing::Channels)
{
}

bool TimedWavFile::open(const QString &path)
{
    return m_writer.open(path, m_sampleRate);
}

void TimedWavFile::push(const float *left, const float *right, int frames)
{
    m_ring.write(left, right, frames);
}

// O que está no anel conta como já gravado na conta do silêncio: ele vai para o fim do
// intervalo. Só o que estava no anel agora entra; o que chegar no meio fica para o próximo drain.
bool TimedWavFile::drain(quint64 nowNs)
{
    const int pending = m_ring.available();
    const quint64 silence = m_timeline.silenceBefore(nowNs, m_writer.framesWritten() + quint64(pending));
    if (silence > 0 && !m_writer.appendSilence(silence))
        return false;
    if (!writeAvailable(pending))
        return false;
    return writeHeaderEveryFewDrains();
}

bool TimedWavFile::finish(quint64 nowNs)
{
    const bool ok = writeAvailable(m_ring.available())
                    && m_writer.appendSilence(m_timeline.missingFrames(nowNs, m_writer.framesWritten()));
    m_writer.close();
    return ok;
}

bool TimedWavFile::writeAvailable(int frames)
{
    while (frames > 0) {
        const int read = m_ring.read(m_block.data(), qMin(frames, BlockFrames));
        if (read <= 0)
            return true;
        if (!m_writer.append(m_block.data(), read))
            return false;
        frames -= read;
    }
    return true;
}

bool TimedWavFile::writeHeaderEveryFewDrains()
{
    if (++m_drainsSinceHeader < DrainsPerHeader)
        return true;
    m_drainsSinceHeader = 0;
    return m_writer.updateHeader();
}

} // namespace fourclip

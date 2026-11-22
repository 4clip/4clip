#include "ObsAudioIsoFile.h"

#include "Logging.h"

#include <obs.h>

namespace take {

namespace {

constexpr int RingSeconds = 2;        // folga do anel se a thread do Qt atrasar
constexpr int BlockFrames = 1024;     // quadros por leitura do anel
constexpr int GapToleranceMs = 250;   // atraso abaixo disso não vira silêncio
constexpr int DrainsPerHeader = 10;   // cabeçalho reescrito a cada ~1 s (drain a cada 100 ms)
constexpr int MillisecondsPerSecond = 1000;

} // namespace

ObsAudioIsoFile::ObsAudioIsoFile(InputId input, int sampleRate, quint64 startNs)
    : m_input(input)
    , m_sampleRate(sampleRate)
    , m_ring(RingSeconds * sampleRate)
    , m_timeline(sampleRate, startNs, quint64(sampleRate) * GapToleranceMs / MillisecondsPerSecond)
    , m_block(std::size_t(BlockFrames) * AudioRing::Channels)
{
}

ObsAudioIsoFile::~ObsAudioIsoFile()
{
    detach();
}

bool ObsAudioIsoFile::open(const QString &path)
{
    if (!m_writer.open(path, m_sampleRate))
        return false;
    qCInfo(lcOutput) << "ISO (WAV) do input" << m_input << "em" << path;
    return true;
}

void ObsAudioIsoFile::attach(obs_source_t *source)
{
    detach();
    if (!source)
        return;
    m_source = source; // OBSSource pega uma referência
    obs_source_add_audio_capture_callback(m_source, &ObsAudioIsoFile::receive, this);
}

// Ao voltar de obs_source_remove_audio_capture_callback a libobs não chama mais receive.
void ObsAudioIsoFile::detach()
{
    if (!m_source)
        return;
    obs_source_remove_audio_capture_callback(m_source, &ObsAudioIsoFile::receive, this);
    m_source = nullptr;
}

// Thread de áudio da fonte: sem trava, sem alocar, sem disco.
void ObsAudioIsoFile::receive(void *param, obs_source_t *, const audio_data *data, bool)
{
    if (!data || !data->data[0] || data->frames == 0)
        return;
    auto *file = static_cast<ObsAudioIsoFile *>(param);
    file->m_ring.write(reinterpret_cast<const float *>(data->data[0]), reinterpret_cast<const float *>(data->data[1]),
                       int(data->frames));
}

bool ObsAudioIsoFile::drain(quint64 nowNs)
{
    if (!writeAvailable())
        return false;
    const quint64 silence = m_timeline.silenceBefore(nowNs, m_writer.framesWritten());
    if (silence > 0 && !m_writer.appendSilence(silence))
        return false;
    if (++m_drainsSinceHeader < DrainsPerHeader)
        return true;
    m_drainsSinceHeader = 0;
    return m_writer.updateHeader();
}

bool ObsAudioIsoFile::finish(quint64 nowNs)
{
    detach();
    const bool ok = writeAvailable()
                    && m_writer.appendSilence(m_timeline.missingFrames(nowNs, m_writer.framesWritten()));
    m_writer.close();
    return ok;
}

// O que o anel descartou (a thread do Qt atrasou mais que RingSeconds) volta como silêncio pelo
// AudioTimeline; aqui só vai para o log.
bool ObsAudioIsoFile::writeAvailable()
{
    const quint64 dropped = m_ring.droppedFrames();
    if (dropped != m_dropped) {
        qCWarning(lcOutput) << "ISO (WAV) do input" << m_input << "perdeu" << (dropped - m_dropped) << "quadros";
        m_dropped = dropped;
    }
    while (true) {
        const int read = m_ring.read(m_block.data(), BlockFrames);
        if (read <= 0)
            return true;
        if (!m_writer.append(m_block.data(), read))
            return false;
    }
}

} // namespace take

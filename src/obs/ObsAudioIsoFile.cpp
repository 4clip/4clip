#include "ObsAudioIsoFile.h"

#include "Logging.h"

#include <obs.h>

namespace fourclip {

ObsAudioIsoFile::ObsAudioIsoFile(InputId input, int sampleRate, quint64 startNs)
    : m_input(input)
    , m_file(sampleRate, startNs)
{
}

ObsAudioIsoFile::~ObsAudioIsoFile()
{
    detach();
}

bool ObsAudioIsoFile::open(const QString &path)
{
    if (!m_file.open(path))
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
    file->m_file.push(reinterpret_cast<const float *>(data->data[0]), reinterpret_cast<const float *>(data->data[1]),
                       int(data->frames));
}

bool ObsAudioIsoFile::drain(quint64 nowNs)
{
    logDropped();
    return m_file.drain(nowNs);
}

bool ObsAudioIsoFile::finish(quint64 nowNs)
{
    detach();
    logDropped();
    return m_file.finish(nowNs);
}

// O que o anel descartou (a thread do Qt atrasou demais) volta como silêncio pelo
// TimedWavFile; aqui só vai para o log.
void ObsAudioIsoFile::logDropped()
{
    const quint64 dropped = m_file.droppedFrames();
    if (dropped == m_dropped)
        return;
    qCWarning(lcOutput) << "ISO (WAV) do input" << m_input << "perdeu" << (dropped - m_dropped) << "quadros";
    m_dropped = dropped;
}

} // namespace fourclip

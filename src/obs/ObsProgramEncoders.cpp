#include "ObsProgramEncoders.h"

#include "ObsEncoders.h"

namespace fourclip {

namespace {

// Ainda guardado e livre para trocar: nenhuma saída usando.
bool idle(obs_encoder_t *encoder)
{
    return !encoder || !obs_encoder_active(encoder);
}

} // namespace

OBSEncoder ObsProgramEncoders::video(const OutputEncoding &encoding)
{
    // A mixagem do som não muda o vídeo: gravação num bus e replay no Master dividem o encoder.
    OutputEncoding key = encoding;
    key.audioMix = AudioMixes::Master;
    if (m_video && m_videoEncoding == key)
        return OBSEncoder(m_video.Get());
    if (!idle(m_video))
        return OBSEncoder(ObsEncoders::createVideo(encoding, "4clip · vídeo", obs_get_video()).Get());
    m_video = ObsEncoders::createVideo(encoding, "4clip · vídeo", obs_get_video());
    m_videoEncoding = key;
    return OBSEncoder(m_video.Get());
}

OBSEncoder ObsProgramEncoders::audio(int kbps, int mix)
{
    if (m_audio && m_audioKbps == kbps && m_audioMix == mix)
        return OBSEncoder(m_audio.Get());
    if (!idle(m_audio))
        return OBSEncoder(ObsEncoders::createAudio(kbps, mix, "4clip · áudio", m_master).Get());
    m_audio = ObsEncoders::createAudio(kbps, mix, "4clip · áudio", m_master);
    m_audioKbps = kbps;
    m_audioMix = mix;
    return OBSEncoder(m_audio.Get());
}

void ObsProgramEncoders::setMasterAudio(audio_t *master)
{
    m_master = master;
    if (idle(m_audio))
        m_audio = nullptr;
}

void ObsProgramEncoders::forgetVideo()
{
    m_video = nullptr;
}

} // namespace fourclip

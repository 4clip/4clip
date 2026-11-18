#include "ObsProgramEncoders.h"

#include "ObsEncoders.h"

namespace take {

namespace {

// Ainda guardado e livre para trocar: nenhuma saída usando.
bool idle(obs_encoder_t *encoder)
{
    return !encoder || !obs_encoder_active(encoder);
}

} // namespace

OBSEncoder ObsProgramEncoders::video(const OutputEncoding &encoding)
{
    if (m_video && m_videoEncoding == encoding)
        return OBSEncoder(m_video.Get());
    if (!idle(m_video))
        return OBSEncoder(ObsEncoders::createVideo(encoding, "Take · vídeo", obs_get_video()).Get());
    m_video = ObsEncoders::createVideo(encoding, "Take · vídeo", obs_get_video());
    m_videoEncoding = encoding;
    return OBSEncoder(m_video.Get());
}

OBSEncoder ObsProgramEncoders::audio(int kbps)
{
    if (m_audio && m_audioKbps == kbps)
        return OBSEncoder(m_audio.Get());
    if (!idle(m_audio))
        return OBSEncoder(ObsEncoders::createAudio(kbps, "Take · áudio").Get());
    m_audio = ObsEncoders::createAudio(kbps, "Take · áudio");
    m_audioKbps = kbps;
    return OBSEncoder(m_audio.Get());
}

void ObsProgramEncoders::forgetVideo()
{
    m_video = nullptr;
}

} // namespace take

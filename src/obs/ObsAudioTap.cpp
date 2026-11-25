#include "ObsAudioTap.h"

#include "AudioRing.h"

#include <obs.h>

namespace fourclip {

ObsAudioTap::ObsAudioTap(audio_t *source, int mix, AudioRing &ring, int sampleRate)
    : m_source(source ? source : obs_get_audio())
    , m_mix(std::size_t(mix))
    , m_ring(ring)
{
    audio_convert_info conversion{};
    conversion.samples_per_sec = uint32_t(sampleRate);
    conversion.format = AUDIO_FORMAT_FLOAT_PLANAR;
    conversion.speakers = SPEAKERS_STEREO;
    audio_output_connect(m_source, m_mix, &conversion, &ObsAudioTap::receive, this);
}

ObsAudioTap::~ObsAudioTap()
{
    audio_output_disconnect(m_source, m_mix, &ObsAudioTap::receive, this);
}

void ObsAudioTap::receive(void *param, std::size_t, audio_data *data)
{
    if (!data || !data->data[0])
        return;
    auto *tap = static_cast<ObsAudioTap *>(param);
    tap->m_ring.write(reinterpret_cast<const float *>(data->data[0]), reinterpret_cast<const float *>(data->data[1]),
                      int(data->frames));
}

} // namespace fourclip

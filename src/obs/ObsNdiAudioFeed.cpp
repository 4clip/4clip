#include "ObsNdiAudioFeed.h"

#include "NdiFrames.h"
#include "NdiSendWorker.h"

namespace fourclip {

namespace {

constexpr std::size_t MasterMix = 0;

} // namespace

ObsNdiAudioFeed::ObsNdiAudioFeed(audio_t *master, int sampleRate, NdiSendWorker &worker)
    : m_audio(master ? master : obs_get_audio())
    , m_worker(worker)
{
    m_worker.configureAudio(sampleRate);
    audio_convert_info conversion{};
    conversion.samples_per_sec = uint32_t(sampleRate);
    conversion.format = AUDIO_FORMAT_FLOAT_PLANAR;
    conversion.speakers = SPEAKERS_STEREO;
    m_connected = m_audio && audio_output_connect(m_audio, MasterMix, &conversion, &ObsNdiAudioFeed::receive, this);
}

ObsNdiAudioFeed::~ObsNdiAudioFeed()
{
    if (m_connected)
        audio_output_disconnect(m_audio, MasterMix, &ObsNdiAudioFeed::receive, this);
}

// Thread de áudio da libobs: sem trava longa, sem alocar, sem Qt.
void ObsNdiAudioFeed::receive(void *param, std::size_t, audio_data *data)
{
    if (!data || !data->data[0])
        return;
    auto *feed = static_cast<ObsNdiAudioFeed *>(param);
    NdiAudioBlock block;
    block.planes[0] = reinterpret_cast<const float *>(data->data[0]);
    block.planes[1] = reinterpret_cast<const float *>(data->data[1]);
    block.frames = int(data->frames);
    block.timestampNs = std::int64_t(data->timestamp);
    feed->m_worker.pushAudio(block);
}

} // namespace fourclip

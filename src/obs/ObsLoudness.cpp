#include "ObsLoudness.h"

#include <obs.h>

#include <utility>

namespace fourclip {

namespace {

constexpr std::size_t ProgramMix = 0;
constexpr uint32_t MeterSampleRate = 48000;
// Relata a cada 2 blocos de 100 ms: cerca de 5 vezes por segundo.
constexpr std::size_t BlocksPerReport = 2;

audio_convert_info meterConversion()
{
    audio_convert_info conversion{};
    conversion.samples_per_sec = MeterSampleRate;
    conversion.format = AUDIO_FORMAT_FLOAT_PLANAR;
    conversion.speakers = SPEAKERS_STEREO;
    conversion.allow_clipping = true; // o medidor precisa ver o que passa de 0 dBFS
    return conversion;
}

} // namespace

ObsLoudness::ObsLoudness(Callback onLoudness, audio_t *source)
    : m_onLoudness(std::move(onLoudness))
    , m_source(source ? source : obs_get_audio())
    , m_meter(MeterSampleRate)
{
    const audio_convert_info conversion = meterConversion();
    audio_output_connect(m_source, ProgramMix, &conversion, &ObsLoudness::receiveAudio, this);
}

// Ao voltar de audio_output_disconnect a libobs não chama mais receiveAudio.
ObsLoudness::~ObsLoudness()
{
    audio_output_disconnect(m_source, ProgramMix, &ObsLoudness::receiveAudio, this);
}

void ObsLoudness::receiveAudio(void *param, std::size_t /*mix*/, audio_data *data)
{
    if (data)
        static_cast<ObsLoudness *>(param)->measure(*data);
}

void ObsLoudness::measure(const audio_data &data)
{
    const auto *left = reinterpret_cast<const float *>(data.data[0]);
    const auto *right = reinterpret_cast<const float *>(data.data[1]);
    if (!left || !right)
        return;

    m_meter.addStereo(left, right, data.frames);
    if (m_meter.completedBlocks() - m_reportedBlocks < BlocksPerReport)
        return;

    m_reportedBlocks = m_meter.completedBlocks();
    if (m_onLoudness)
        m_onLoudness(m_meter.momentaryLufs(), m_meter.shortTermLufs());
}

} // namespace fourclip

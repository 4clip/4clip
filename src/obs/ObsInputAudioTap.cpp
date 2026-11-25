#include "ObsInputAudioTap.h"

#include "AudioRing.h"

#include <obs.h>

#include <algorithm>
#include <array>

namespace fourclip {

namespace {

// Bloco de pilha para aplicar o ganho sem alocar na thread de áudio.
constexpr int BlockFrames = 512;

} // namespace

ObsInputAudioTap::ObsInputAudioTap(obs_source_t *source, AudioRing &ring)
    : m_source(source)
    , m_ring(ring)
{
    obs_source_add_audio_capture_callback(m_source, &ObsInputAudioTap::receive, this);
}

ObsInputAudioTap::~ObsInputAudioTap()
{
    obs_source_remove_audio_capture_callback(m_source, &ObsInputAudioTap::receive, this);
}

void ObsInputAudioTap::receive(void *param, obs_source_t *source, const audio_data *data, bool)
{
    if (!data || !data->data[0])
        return;
    auto *tap = static_cast<ObsInputAudioTap *>(param);
    tap->write(reinterpret_cast<const float *>(data->data[0]), reinterpret_cast<const float *>(data->data[1]),
               int(data->frames), obs_source_get_volume(source));
}

void ObsInputAudioTap::write(const float *left, const float *right, int frames, float gain)
{
    std::array<float, BlockFrames> leftBlock;
    std::array<float, BlockFrames> rightBlock;
    for (int offset = 0; offset < frames; offset += BlockFrames) {
        const int count = std::min(BlockFrames, frames - offset);
        for (int i = 0; i < count; ++i) {
            leftBlock[std::size_t(i)] = left[offset + i] * gain;
            rightBlock[std::size_t(i)] = (right ? right[offset + i] : left[offset + i]) * gain;
        }
        m_ring.write(leftBlock.data(), rightBlock.data(), count);
    }
}

} // namespace fourclip

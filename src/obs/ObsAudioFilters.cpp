#include "ObsAudioFilters.h"

namespace take {
namespace ObsAudioFilters {

// TODO(aba Áudio): volume, sync offset e filtros noise_gate_filter / compressor_filter.
void apply(const std::vector<obs_source_t *> &sources, const InputAudio &audio)
{
    Q_UNUSED(sources)
    Q_UNUSED(audio)
}

} // namespace ObsAudioFilters
} // namespace take

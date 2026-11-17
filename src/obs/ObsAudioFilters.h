#pragma once

#include "InputAudio.h"

#include <obs.hpp>

#include <vector>

namespace take {
namespace ObsAudioFilters {

// Aplica a aba Áudio (ganho, atraso, noise gate, compressor) nas fontes do input.
// Fontes sem áudio são ignoradas. Chamar de novo atualiza, sem duplicar filtros.
void apply(const std::vector<obs_source_t *> &sources, const InputAudio &audio);

} // namespace ObsAudioFilters
} // namespace take

#pragma once

#include "InputAudio.h"

#include <obs.hpp>

#include <vector>

namespace fourclip {
namespace ObsAudioFilters {

// Aplica a aba Áudio (ganho, atraso, noise gate, equalizador, compressor) nas fontes do input.
// Fontes sem áudio são ignoradas. Chamar de novo atualiza, sem duplicar filtros. A cadeia fica
// sempre na ordem gate → equalizador → compressor, qualquer que seja a ordem em que o operador
// os liga (vale para os filtros criados daqui em diante; os de presets antigos são refeitos ao
// abrir o projeto). Nomes dos filtros: "4clip · noise gate", "4clip · equalizador",
// "4clip · compressor".
void apply(const std::vector<obs_source_t *> &sources, const InputAudio &audio);

} // namespace ObsAudioFilters
} // namespace fourclip

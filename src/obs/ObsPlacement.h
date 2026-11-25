#pragma once

#include "Placement.h"
#include "Project.h"

#include <obs.hpp>

namespace fourclip {
namespace ObsPlacement {

// Posiciona um item de cena que mostra um quadro inteiro do canvas (o conteúdo de um
// input, ou outro input usado como camada) conforme o Placement.
void apply(obs_sceneitem_t *item, const Placement &placement, const VideoFormat &format);

} // namespace ObsPlacement
} // namespace fourclip

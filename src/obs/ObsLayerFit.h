#pragma once

#include "ObsSourceFactory.h"
#include "Project.h"

#include <obs.hpp>

namespace fourclip {
namespace ObsLayerFit {

// Posiciona o item de uma camada da fábrica na cena conteúdo, conforme o LayerFit dela.
void apply(obs_sceneitem_t *item, const ObsLayer &layer, const VideoFormat &format);

} // namespace ObsLayerFit
} // namespace fourclip

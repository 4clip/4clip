#pragma once

#include "InputLayer.h"
#include "Project.h"

#include <obs.hpp>

#include <functional>

namespace fourclip {
namespace ObsLayerStack {

// Cena de outro input (sem transferir posse), ou nullptr se ele não existe.
using SceneLookup = std::function<obs_source_t *(InputId input)>;

// Troca as camadas da cena externa de um input: tudo o que não é `content` sai, e cada
// InputLayer entra por cima, na ordem da lista, posicionada com ObsPlacement.
void apply(obs_scene_t *outer, obs_sceneitem_t *content, const QList<InputLayer> &layers,
           const SceneLookup &lookup, const VideoFormat &format);

} // namespace ObsLayerStack
} // namespace fourclip

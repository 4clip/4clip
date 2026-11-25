#pragma once

#include "FrameFit.h"
#include "Project.h"

#include <obs.hpp>

namespace fourclip {

// Enquadramento (FrameFits) no item da fonte de vídeo dentro da cena conteúdo do input. Cada
// modo desfaz o que os outros ligam (recorte nas bordas, alinhamento, escala), então trocar de
// modo ao vivo não deixa resto do anterior. O zoom da aba Posição vale por cima (ObsPlacement,
// no item do conteúdo).
namespace ObsFrameFit {

// item nulo (input sem fonte de vídeo, placeholder): nada.
void apply(obs_sceneitem_t *item, FrameFit fit, const VideoFormat &format);

} // namespace ObsFrameFit
} // namespace fourclip

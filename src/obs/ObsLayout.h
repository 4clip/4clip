#pragma once

#include "Project.h"

#include <obs.hpp>

namespace airo {
namespace ObsLayout {

// Margem das camadas que cabem na tela: 8% de cada lado, como a área segura de TV.
inline constexpr float SafeMargin = 0.08f;

// Enquadra o item no quadro do canvas, com margem (0 = tela toda).
void fitInto(obs_sceneitem_t *item, const VideoFormat &format, float margin, obs_bounds_type bounds);
// Tamanho natural, preso ao canto superior direito da área segura.
void pinTopRight(obs_sceneitem_t *item, const VideoFormat &format);

} // namespace ObsLayout
} // namespace airo

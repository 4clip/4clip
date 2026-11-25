#pragma once

#include "Project.h"

#include <QRectF>

#include <obs.hpp>

namespace fourclip {
namespace ObsLayout {

// Margem das camadas que cabem na tela: 8% de cada lado, como a área segura de TV.
inline constexpr float SafeMargin = 0.08f;

// Enquadra o item no quadro do canvas, com margem (0 = tela toda).
void fitInto(obs_sceneitem_t *item, const VideoFormat &format, float margin, obs_bounds_type bounds);
// Enquadra o item numa área do quadro (frações: x, y, largura, altura), alinhado por `alignment`.
void fitIntoArea(obs_sceneitem_t *item, const VideoFormat &format, QRectF area, obs_bounds_type bounds,
                 uint32_t alignment);
// Tamanho natural, preso ao canto superior direito da área segura.
void pinTopRight(obs_sceneitem_t *item, const VideoFormat &format);

} // namespace ObsLayout
} // namespace fourclip

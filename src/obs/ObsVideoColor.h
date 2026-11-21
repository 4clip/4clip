#pragma once

#include "VideoColor.h"

#include <obs.h>

namespace take {

// Espaço e faixa de cor do preset no obs_video_info (obs_reset_video). Valem para o program e
// para tudo que lê o vídeo da libobs: gravação, transmissão, MultiCorder, replay e telão.
namespace ObsVideoColor {

video_colorspace colorspace(VideoColor::Space space);
video_range_type range(VideoColor::Range range);

} // namespace ObsVideoColor
} // namespace take

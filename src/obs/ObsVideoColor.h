#pragma once

#include "VideoColor.h"

#include <obs.h>

namespace fourclip {

// Espaço e faixa de cor do preset no obs_video_info (obs_reset_video). Valem na conversão do
// vídeo para os encoders (NV12): gravação, transmissão, MultiCorder e replay. O telão, o preview e
// o program do 4clip são obs_display em RGB e não mudam com a faixa.
namespace ObsVideoColor {

video_colorspace colorspace(VideoColor::Space space);
video_range_type range(VideoColor::Range range);

} // namespace ObsVideoColor
} // namespace fourclip

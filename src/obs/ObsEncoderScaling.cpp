#include "ObsEncoderScaling.h"

#include <cstdint>

namespace fourclip {
namespace ObsEncoderScaling {

namespace {

bool sameAsVideo(obs_encoder_t *encoder, int width, int height)
{
    video_t *video = obs_encoder_video(encoder);
    const video_output_info *info = video ? video_output_get_info(video) : nullptr;
    return info && info->width == uint32_t(width) && info->height == uint32_t(height);
}

} // namespace

void apply(obs_encoder_t *encoder, int width, int height, obs_scale_type filter)
{
    if (!encoder || width <= 0 || height <= 0 || sameAsVideo(encoder, width, height))
        return; // encoder novo já vem sem escala (tamanho 0 e OBS_SCALE_DISABLE)
    obs_encoder_set_scaled_size(encoder, uint32_t(width), uint32_t(height));
    obs_encoder_set_gpu_scale_type(encoder, filter);
}

} // namespace ObsEncoderScaling
} // namespace fourclip

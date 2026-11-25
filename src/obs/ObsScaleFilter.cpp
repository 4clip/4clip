#include "ObsScaleFilter.h"

namespace fourclip {
namespace ObsScaleFilter {

obs_scale_type fromQuality(VideoProcessing::ScaleQuality quality)
{
    switch (quality) {
    case VideoProcessing::ScaleQuality::Bicubic: return OBS_SCALE_BICUBIC;
    case VideoProcessing::ScaleQuality::Bilinear: return OBS_SCALE_BILINEAR;
    case VideoProcessing::ScaleQuality::Lanczos: return OBS_SCALE_LANCZOS;
    }
    return OBS_SCALE_BICUBIC;
}

void apply(obs_scene_t *scene, obs_scale_type filter)
{
    if (!scene)
        return;
    obs_scene_enum_items(
        scene,
        [](obs_scene_t *, obs_sceneitem_t *item, void *param) {
            obs_sceneitem_set_scale_filter(item, *static_cast<const obs_scale_type *>(param));
            return true;
        },
        &filter);
}

} // namespace ObsScaleFilter
} // namespace fourclip

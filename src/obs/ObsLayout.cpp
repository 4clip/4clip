#include "ObsLayout.h"

#include <graphics/vec2.h>

namespace fourclip {
namespace ObsLayout {

void fitInto(obs_sceneitem_t *item, const VideoFormat &format, float margin, obs_bounds_type bounds)
{
    const auto width = static_cast<float>(format.width);
    const auto height = static_cast<float>(format.height);

    vec2 position;
    vec2_set(&position, width * margin, height * margin);
    vec2 size;
    vec2_set(&size, width * (1.0f - 2 * margin), height * (1.0f - 2 * margin));

    obs_sceneitem_set_pos(item, &position);
    obs_sceneitem_set_bounds_type(item, bounds);
    obs_sceneitem_set_bounds_alignment(item, OBS_ALIGN_CENTER);
    obs_sceneitem_set_bounds(item, &size);
}

void fitIntoArea(obs_sceneitem_t *item, const VideoFormat &format, QRectF area, obs_bounds_type bounds,
                 uint32_t alignment)
{
    const auto width = static_cast<float>(format.width);
    const auto height = static_cast<float>(format.height);

    vec2 position;
    vec2_set(&position, width * static_cast<float>(area.x()), height * static_cast<float>(area.y()));
    vec2 size;
    vec2_set(&size, width * static_cast<float>(area.width()), height * static_cast<float>(area.height()));

    obs_sceneitem_set_pos(item, &position);
    obs_sceneitem_set_bounds_type(item, bounds);
    obs_sceneitem_set_bounds_alignment(item, alignment);
    obs_sceneitem_set_bounds(item, &size);
}

void pinTopRight(obs_sceneitem_t *item, const VideoFormat &format)
{
    vec2 position;
    vec2_set(&position, static_cast<float>(format.width) * (1.0f - SafeMargin),
             static_cast<float>(format.height) * SafeMargin);
    obs_sceneitem_set_alignment(item, OBS_ALIGN_TOP | OBS_ALIGN_RIGHT);
    obs_sceneitem_set_pos(item, &position);
}

} // namespace ObsLayout
} // namespace fourclip

#include "ObsPlacement.h"

namespace fourclip {
namespace ObsPlacement {

namespace {

// Identidade: o transform padrão do item (canto em 0,0, escala 1), o mesmo de antes da aba.
void applyIdentity(obs_sceneitem_t *item)
{
    const vec2 origin{};
    vec2 unit;
    vec2_set(&unit, 1.0f, 1.0f);
    const obs_sceneitem_crop noCrop{};
    obs_sceneitem_set_alignment(item, OBS_ALIGN_TOP | OBS_ALIGN_LEFT);
    obs_sceneitem_set_pos(item, &origin);
    obs_sceneitem_set_scale(item, &unit);
    obs_sceneitem_set_rot(item, 0.0f);
    obs_sceneitem_set_crop(item, &noCrop);
}

// Centro do item no canvas: pan em metades do quadro, Y positivo para cima.
vec2 centerOf(const Placement &placement, const VideoFormat &format)
{
    const double halfW = format.width / 2.0;
    const double halfH = format.height / 2.0;
    vec2 center;
    vec2_set(&center, float(halfW + placement.panX * halfW), float(halfH - placement.panY * halfH));
    return center;
}

void applyTransform(obs_sceneitem_t *item, const Placement &placement, const VideoFormat &format)
{
    const vec2 center = centerOf(placement, format);
    vec2 scale;
    vec2_set(&scale, float(placement.zoom), float(placement.zoom));
    const obs_sceneitem_crop crop{placement.crop.left, placement.crop.top, placement.crop.right,
                                  placement.crop.bottom};
    obs_sceneitem_set_alignment(item, OBS_ALIGN_CENTER);
    obs_sceneitem_set_pos(item, &center);
    obs_sceneitem_set_scale(item, &scale);
    obs_sceneitem_set_rot(item, float(placement.rotation));
    obs_sceneitem_set_crop(item, &crop);
}

} // namespace

void apply(obs_sceneitem_t *item, const Placement &placement, const VideoFormat &format)
{
    if (!item)
        return;
    obs_sceneitem_defer_update_begin(item);
    obs_sceneitem_set_bounds_type(item, OBS_BOUNDS_NONE);
    if (placement.isIdentity())
        applyIdentity(item);
    else
        applyTransform(item, placement, format);
    obs_sceneitem_defer_update_end(item);
}

} // namespace ObsPlacement
} // namespace fourclip

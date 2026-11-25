#include "ObsLayerFit.h"

#include "ObsFrameFit.h"
#include "ObsLayout.h"

namespace fourclip {
namespace ObsLayerFit {

void apply(obs_sceneitem_t *item, const ObsLayer &layer, const VideoFormat &format)
{
    switch (layer.fit) {
    case LayerFit::Fill: ObsLayout::fitInto(item, format, 0.0f, OBS_BOUNDS_STRETCH); break;
    case LayerFit::Contain: ObsLayout::fitInto(item, format, ObsLayout::SafeMargin, OBS_BOUNDS_SCALE_INNER); break;
    case LayerFit::TopRight: ObsLayout::pinTopRight(item, format); break;
    case LayerFit::Whole: ObsLayout::fitInto(item, format, 0.0f, OBS_BOUNDS_SCALE_INNER); break;
    case LayerFit::Frame: ObsFrameFit::apply(item, layer.frame, format); break;
    case LayerFit::AreaFill: ObsLayout::fitIntoArea(item, format, layer.area, OBS_BOUNDS_STRETCH, OBS_ALIGN_CENTER); break;
    case LayerFit::AreaText: ObsLayout::fitIntoArea(item, format, layer.area, OBS_BOUNDS_MAX_ONLY, OBS_ALIGN_LEFT); break;
    }
}

} // namespace ObsLayerFit
} // namespace fourclip

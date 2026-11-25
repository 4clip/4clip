#include "ObsFrameFit.h"

#include "ObsLayout.h"

#include <graphics/vec2.h>

namespace fourclip::ObsFrameFit {

namespace {

// Volta ao transform de quem usa caixa (bounds): canto em 0,0, escala 1, sem recorte de borda.
void reset(obs_sceneitem_t *item)
{
    vec2 unit;
    vec2_set(&unit, 1.0f, 1.0f);
    obs_sceneitem_set_alignment(item, OBS_ALIGN_TOP | OBS_ALIGN_LEFT);
    obs_sceneitem_set_scale(item, &unit);
    obs_sceneitem_set_bounds_crop(item, false);
}

// Tamanho natural, com o centro da fonte no centro do quadro.
void centerNatural(obs_sceneitem_t *item, const VideoFormat &format)
{
    vec2 center;
    vec2_set(&center, static_cast<float>(format.width) / 2.0f, static_cast<float>(format.height) / 2.0f);
    obs_sceneitem_set_bounds_type(item, OBS_BOUNDS_NONE);
    obs_sceneitem_set_alignment(item, OBS_ALIGN_CENTER);
    obs_sceneitem_set_pos(item, &center);
}

void applyMode(obs_sceneitem_t *item, FrameFit fit, const VideoFormat &format)
{
    constexpr float NoMargin = 0.0f;
    switch (fit) {
    case FrameFit::Fit: ObsLayout::fitInto(item, format, NoMargin, OBS_BOUNDS_SCALE_INNER); break;
    case FrameFit::Fill:
        // A sobra fica de fora até quando o input vira camada pequena (PiP).
        ObsLayout::fitInto(item, format, NoMargin, OBS_BOUNDS_SCALE_OUTER);
        obs_sceneitem_set_bounds_crop(item, true);
        break;
    case FrameFit::Stretch: ObsLayout::fitInto(item, format, NoMargin, OBS_BOUNDS_STRETCH); break;
    case FrameFit::Original: centerNatural(item, format); break;
    }
}

} // namespace

void apply(obs_sceneitem_t *item, FrameFit fit, const VideoFormat &format)
{
    if (!item)
        return;
    obs_sceneitem_defer_update_begin(item);
    reset(item);
    applyMode(item, fit, format);
    obs_sceneitem_defer_update_end(item);
}

} // namespace fourclip::ObsFrameFit

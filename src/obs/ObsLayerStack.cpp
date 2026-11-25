#include "ObsLayerStack.h"

#include "ObsPlacement.h"

#include <vector>

namespace fourclip {
namespace ObsLayerStack {

namespace {

// Itens da cena que não são o conteúdo do próprio input (as camadas antigas).
std::vector<obs_sceneitem_t *> itemsBesides(obs_scene_t *scene, obs_sceneitem_t *content)
{
    struct Collect
    {
        obs_sceneitem_t *content;
        std::vector<obs_sceneitem_t *> items;
    } collect{content, {}};

    obs_scene_enum_items(
        scene,
        [](obs_scene_t *, obs_sceneitem_t *item, void *param) {
            auto *state = static_cast<Collect *>(param);
            if (item != state->content)
                state->items.push_back(item);
            return true;
        },
        &collect);
    return collect.items;
}

void removeOldLayers(obs_scene_t *outer, obs_sceneitem_t *content)
{
    for (obs_sceneitem_t *item : itemsBesides(outer, content))
        obs_sceneitem_remove(item);
}

void addLayer(obs_scene_t *outer, const InputLayer &layer, const SceneLookup &lookup,
              const VideoFormat &format)
{
    obs_source_t *source = lookup(layer.input);
    if (!source)
        return;
    obs_sceneitem_t *item = obs_scene_add(outer, source);
    ObsPlacement::apply(item, layer.placement, format);
}

} // namespace

void apply(obs_scene_t *outer, obs_sceneitem_t *content, const QList<InputLayer> &layers,
           const SceneLookup &lookup, const VideoFormat &format)
{
    if (!outer)
        return;
    removeOldLayers(outer, content);
    for (const InputLayer &layer : layers)
        addLayer(outer, layer, lookup, format);
}

} // namespace ObsLayerStack
} // namespace fourclip

#include "ObsInputScenes.h"

#include <graphics/vec2.h>

namespace take {

namespace {

// Margem das camadas "Contain": 8% de cada lado, como a área segura de TV.
constexpr float SafeMargin = 0.08f;

} // namespace

void ObsInputScenes::rebuild(const QList<Input> &inputs, const ObsSourceFactory &factory, const VideoFormat &format)
{
    clear();
    for (const Input &input : inputs)
        m_entries.emplace(input.id, buildScene(input, factory, format));
}

void ObsInputScenes::add(const Input &input, const ObsSourceFactory &factory, const VideoFormat &format)
{
    m_entries.insert_or_assign(input.id, buildScene(input, factory, format));
}

void ObsInputScenes::update(const Input &input, const ObsSourceFactory &factory, const VideoFormat &format)
{
    const auto it = m_entries.find(input.id);
    if (it == m_entries.end()) {
        add(input, factory, format);
        return;
    }
    Entry &entry = it->second;
    removeAllItems(entry.scene);
    entry.layers = factory.layersFor(input, format);
    for (const ObsLayer &layer : entry.layers)
        addLayer(entry.scene, layer, format);
}

void ObsInputScenes::remove(InputId input)
{
    m_entries.erase(input);
}

void ObsInputScenes::clear()
{
    m_entries.clear();
}

obs_source_t *ObsInputScenes::sceneSource(InputId input) const
{
    const auto it = m_entries.find(input);
    return it != m_entries.end() ? obs_scene_get_source(it->second.scene) : nullptr;
}

ObsInputScenes::Entry ObsInputScenes::buildScene(const Input &input, const ObsSourceFactory &factory,
                                                 const VideoFormat &format)
{
    Entry entry;
    // Cena privada: não aparece em listas da libobs e vai para o canvas principal (o aviso
    // "without specifying a canvas" no log é esperado e inofensivo).
    entry.scene = obs_scene_create_private(input.name.toUtf8().constData());
    entry.layers = factory.layersFor(input, format);
    for (const ObsLayer &layer : entry.layers)
        addLayer(entry.scene, layer, format);
    return entry;
}

void ObsInputScenes::addLayer(obs_scene_t *scene, const ObsLayer &layer, const VideoFormat &format)
{
    if (!layer.source)
        return;

    obs_sceneitem_t *item = obs_scene_add(scene, layer.source);
    switch (layer.fit) {
    case LayerFit::Fill: fitInto(item, format, 0.0f, OBS_BOUNDS_STRETCH); return;
    case LayerFit::Contain: fitInto(item, format, SafeMargin, OBS_BOUNDS_SCALE_INNER); return;
    case LayerFit::TopRight: pinTopRight(item, format); return;
    }
}

void ObsInputScenes::removeAllItems(obs_scene_t *scene)
{
    obs_scene_enum_items(
        scene,
        [](obs_scene_t *, obs_sceneitem_t *item, void *) {
            obs_sceneitem_remove(item);
            return true;
        },
        nullptr);
}

void ObsInputScenes::fitInto(obs_sceneitem_t *item, const VideoFormat &format, float margin, obs_bounds_type bounds)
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

void ObsInputScenes::pinTopRight(obs_sceneitem_t *item, const VideoFormat &format)
{
    vec2 position;
    vec2_set(&position, static_cast<float>(format.width) * (1.0f - SafeMargin),
             static_cast<float>(format.height) * SafeMargin);
    obs_sceneitem_set_alignment(item, OBS_ALIGN_TOP | OBS_ALIGN_RIGHT);
    obs_sceneitem_set_pos(item, &position);
}

} // namespace take

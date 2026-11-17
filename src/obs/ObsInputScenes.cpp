#include "ObsInputScenes.h"

#include "ObsLayout.h"
#include "SlideDeck.h"

#include <QSize>

#include <utility>

namespace take {

void ObsInputScenes::setCallbacks(SequenceCallback onSequence, ErrorCallback onError)
{
    m_onSequence = std::move(onSequence);
    m_onError = std::move(onError);
}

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
    entry.player.reset();
    removeAllItems(entry.scene);
    fillScene(entry, input, factory, format);
}

void ObsInputScenes::remove(InputId input)
{
    m_entries.erase(input);
}

void ObsInputScenes::clear()
{
    m_entries.clear();
}

void ObsInputScenes::stepSequence(InputId input, int delta)
{
    const auto it = m_entries.find(input);
    if (it != m_entries.end() && it->second.player)
        it->second.player->step(delta);
}

obs_source_t *ObsInputScenes::sceneSource(InputId input) const
{
    const auto it = m_entries.find(input);
    return it != m_entries.end() ? obs_scene_get_source(it->second.scene) : nullptr;
}

ObsInputScenes::Entry ObsInputScenes::buildScene(const Input &input, const ObsSourceFactory &factory,
                                                 const VideoFormat &format) const
{
    Entry entry;
    // Cena privada: não aparece em listas da libobs e vai para o canvas principal (o aviso
    // "without specifying a canvas" no log é esperado e inofensivo).
    entry.scene = obs_scene_create_private(input.name.toUtf8().constData());
    fillScene(entry, input, factory, format);
    return entry;
}

void ObsInputScenes::fillScene(Entry &entry, const Input &input, const ObsSourceFactory &factory,
                               const VideoFormat &format) const
{
    entry.layers = factory.layersFor(input, format);
    for (const ObsLayer &layer : entry.layers)
        addLayer(entry.scene, layer, format);
    entry.player = makePlayer(entry.scene, input, format);
}

std::unique_ptr<ObsSequencePlayer> ObsInputScenes::makePlayer(obs_scene_t *scene, const Input &input,
                                                              const VideoFormat &format) const
{
    if (input.kind != InputKind::List && input.kind != InputKind::Slides)
        return nullptr;

    const bool slides = input.kind == InputKind::Slides;
    QList<MediaItem> items = slides ? slidePages(input, format)
                                    : MediaItem::fromSettings(input.settings.value(QStringLiteral("items")).toList());
    ObsSequencePlayer::Options options;
    options.advance = slides ? ObsSequencePlayer::Advance::Manual : ObsSequencePlayer::Advance::Automatic;
    options.loop = input.settings.value(QStringLiteral("loop")).toBool();
    options.shuffle = !slides && input.settings.value(QStringLiteral("shuffle")).toBool();

    const InputId id = input.id;
    return std::make_unique<ObsSequencePlayer>(scene, std::move(items), options, format,
                                               [this, id](int index, int count) {
                                                   if (m_onSequence)
                                                       m_onSequence(id, index, count);
                                               });
}

QList<MediaItem> ObsInputScenes::slidePages(const Input &input, const VideoFormat &format) const
{
    QString error;
    const QStringList pages = SlideDeck::renderPages(input.settings.value(QStringLiteral("file")).toString(),
                                                     QSize(format.width, format.height), &error);
    if (!error.isEmpty() && m_onError)
        m_onError(error);

    QList<MediaItem> items;
    for (const QString &page : pages)
        items.append({page, MediaItem::Type::Image, MediaItem::DefaultImageSeconds});
    return items;
}

void ObsInputScenes::addLayer(obs_scene_t *scene, const ObsLayer &layer, const VideoFormat &format)
{
    if (!layer.source)
        return;

    obs_sceneitem_t *item = obs_scene_add(scene, layer.source);
    switch (layer.fit) {
    case LayerFit::Fill: ObsLayout::fitInto(item, format, 0.0f, OBS_BOUNDS_STRETCH); return;
    case LayerFit::Contain: ObsLayout::fitInto(item, format, ObsLayout::SafeMargin, OBS_BOUNDS_SCALE_INNER); return;
    case LayerFit::TopRight: ObsLayout::pinTopRight(item, format); return;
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

} // namespace take

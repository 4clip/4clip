#include "ObsInputScenes.h"

#include "ObsAudioFilters.h"
#include "ObsImageFilters.h"
#include "ObsLayerStack.h"
#include "ObsLayout.h"
#include "ObsPlacement.h"
#include "ObsScaleFilter.h"
#include "ObsSignalProbe.h"
#include "ObsStreamSource.h"
#include "SlideDeck.h"

#include <QSize>

#include <utility>

namespace take {

namespace {

constexpr uint32_t ProgramAudioMixes = AudioMixes::MasterOnly;

} // namespace

void ObsInputScenes::setCallbacks(SequenceCallback onSequence, ErrorCallback onError)
{
    m_onSequence = std::move(onSequence);
    m_onError = std::move(onError);
}

void ObsInputScenes::rebuild(const QList<Input> &inputs, const ObsSourceFactory &factory, const VideoFormat &format)
{
    clear();
    for (const Input &input : inputs)
        add(input, factory, format);
    // Camadas por último: elas usam as cenas dos outros inputs.
    for (const Input &input : inputs)
        setLayers(input.id, input.layers, format);
}

void ObsInputScenes::add(const Input &input, const ObsSourceFactory &factory, const VideoFormat &format)
{
    const auto [it, inserted] = m_entries.insert_or_assign(input.id, buildScene(input, factory, format));
    Q_UNUSED(inserted)
    if (input.kind == InputKind::Plugin)
        applyFrame(it->second, input.id);
    applyOwnTabs(it->second, input, format);
    setLayers(input.id, input.layers, format);
}

void ObsInputScenes::update(const Input &input, const ObsSourceFactory &factory, const VideoFormat &format)
{
    const auto it = m_entries.find(input.id);
    if (it == m_entries.end()) {
        add(input, factory, format);
        return;
    }
    Entry &entry = it->second;
    // As fontes antigas saem antes de as novas abrirem: um stream que escuta numa porta só
    // reabre depois de a fonte anterior soltá-la.
    const auto oldStreams = ObsStreamSource::watch(layerSources(entry));
    releaseSources(entry);
    ObsStreamSource::waitUntilReleased(oldStreams);
    fillScene(entry, input, factory, format);
    if (input.kind == InputKind::Plugin)
        applyFrame(entry, input.id);
    applyOwnTabs(entry, input, format);
    setLayers(input.id, input.layers, format);
}

void ObsInputScenes::setFrame(InputId input, const QString &imageFile)
{
    m_frames[input] = imageFile;
    if (Entry *entry = find(input))
        applyFrame(*entry, input);
}

void ObsInputScenes::applyFrame(Entry &entry, InputId input) const
{
    const auto frame = m_frames.find(input);
    if (frame == m_frames.end() || entry.layers.empty())
        return;
    OBSDataAutoRelease settings = obs_data_create();
    obs_data_set_string(settings, "file", frame->second.toUtf8().constData());
    obs_source_update(entry.layers.front().source, settings);
}

// Removido o input (ou trocada a prévia), a porta de um stream fica livre na volta: o input ou
// rascunho seguinte pode abrir a mesma.
void ObsInputScenes::remove(InputId input)
{
    m_frames.erase(input);
    const auto it = m_entries.find(input);
    if (it == m_entries.end())
        return;
    const auto oldStreams = ObsStreamSource::watch(layerSources(it->second));
    releaseSources(it->second);
    m_entries.erase(it);
    ObsStreamSource::waitUntilReleased(oldStreams);
}

void ObsInputScenes::clear()
{
    std::vector<OBSWeakSourceAutoRelease> oldStreams;
    for (auto &[id, entry] : m_entries) {
        Q_UNUSED(id)
        for (auto &weak : ObsStreamSource::watch(layerSources(entry)))
            oldStreams.push_back(std::move(weak));
        releaseSources(entry);
    }
    m_entries.clear();
    ObsStreamSource::waitUntilReleased(oldStreams);
}

void ObsInputScenes::stepSequence(InputId input, int delta)
{
    const auto it = m_entries.find(input);
    if (it != m_entries.end() && it->second.player)
        it->second.player->step(delta);
}

void ObsInputScenes::setImage(InputId input, const ImageAdjust &image)
{
    if (Entry *entry = find(input))
        ObsImageFilters::apply(obs_scene_get_source(entry->content), image);
}

void ObsInputScenes::setPlacement(InputId input, const Placement &placement, const VideoFormat &format)
{
    if (Entry *entry = find(input))
        ObsPlacement::apply(entry->contentItem, placement, format);
}

void ObsInputScenes::setAudio(InputId input, const InputAudio &audio)
{
    if (Entry *entry = find(input))
        ObsAudioFilters::apply(audioSources(*entry), audio);
}

void ObsInputScenes::setLayers(InputId input, const QList<InputLayer> &layers, const VideoFormat &format)
{
    Entry *entry = find(input);
    if (!entry)
        return;
    const auto lookup = [this](InputId other) { return sceneSource(other); };
    ObsLayerStack::apply(entry->outer, entry->contentItem, layers, lookup, format);
    // Último passo de add e update também: os itens novos (fontes, camadas) ganham o filtro.
    applyScaleFilter(*entry);
}

void ObsInputScenes::setScaleQuality(VideoProcessing::ScaleQuality quality)
{
    m_scaleFilter = ObsScaleFilter::fromQuality(quality);
    for (const auto &[id, entry] : m_entries) {
        Q_UNUSED(id)
        applyScaleFilter(entry);
    }
}

void ObsInputScenes::applyScaleFilter(const Entry &entry) const
{
    ObsScaleFilter::apply(entry.outer, m_scaleFilter);
    ObsScaleFilter::apply(entry.content, m_scaleFilter);
}

obs_source_t *ObsInputScenes::sceneSource(InputId input) const
{
    const auto it = m_entries.find(input);
    return it != m_entries.end() ? obs_scene_get_source(it->second.outer) : nullptr;
}

obs_source_t *ObsInputScenes::mediaSource(InputId input) const
{
    const auto it = m_entries.find(input);
    if (it == m_entries.end())
        return nullptr;
    // Lista e Slides: só a mídia do item atual (numa imagem, nenhuma).
    if (it->second.player)
        return it->second.player->currentMediaSource();
    for (obs_source_t *source : audioSources(it->second)) {
        if (obs_source_get_output_flags(source) & OBS_SOURCE_CONTROLLABLE_MEDIA)
            return source;
    }
    return nullptr;
}

std::vector<std::pair<InputId, obs_source_t *>> ObsInputScenes::mediaSources() const
{
    std::vector<std::pair<InputId, obs_source_t *>> result;
    for (const auto &[id, entry] : m_entries) {
        Q_UNUSED(entry)
        if (obs_source_t *source = mediaSource(id))
            result.emplace_back(id, source);
    }
    return result;
}

std::vector<std::pair<InputId, obs_source_t *>> ObsInputScenes::probedSources() const
{
    std::vector<std::pair<InputId, obs_source_t *>> result;
    for (const auto &[id, entry] : m_entries) {
        for (obs_source_t *source : layerSources(entry)) {
            if (ObsSignalProbe::frames(source))
                result.emplace_back(id, source);
        }
    }
    return result;
}

// Solta as fontes do próprio input na thread do Qt (e não na destruição da cena, que a libobs
// faz noutra thread): assim dá para esperar o stream fechar antes de abrir outro.
void ObsInputScenes::releaseSources(Entry &entry)
{
    entry.player.reset();
    removeAllItems(entry.content);
    entry.layers.clear();
}

std::vector<obs_source_t *> ObsInputScenes::layerSources(const Entry &entry)
{
    std::vector<obs_source_t *> sources;
    for (const ObsLayer &layer : entry.layers) {
        if (layer.source)
            sources.push_back(layer.source);
    }
    return sources;
}

ObsInputScenes::Entry *ObsInputScenes::find(InputId input)
{
    const auto it = m_entries.find(input);
    return it != m_entries.end() ? &it->second : nullptr;
}

ObsInputScenes::Entry ObsInputScenes::buildScene(const Input &input, const ObsSourceFactory &factory,
                                                 const VideoFormat &format) const
{
    Entry entry;
    // Cenas privadas: não aparecem em listas da libobs e vão para o canvas principal (o aviso
    // "without specifying a canvas" no log é esperado e inofensivo).
    const QByteArray name = input.name.toUtf8();
    entry.outer = obs_scene_create_private(name.constData());
    // O som dos inputs vai só para o Master (mixagem 0); os buses A–E recebem só os canais do
    // mixer roteados para eles (AudioRouting). Sem isto a libobs mandaria a cena a todas.
    obs_source_set_audio_mixers(obs_scene_get_source(entry.outer), ProgramAudioMixes);
    entry.content = obs_scene_create_private((name + " · conteúdo").constData());
    entry.contentItem = obs_scene_add(entry.outer, obs_scene_get_source(entry.content));
    fillScene(entry, input, factory, format);
    return entry;
}

void ObsInputScenes::applyOwnTabs(Entry &entry, const Input &input, const VideoFormat &format)
{
    ObsImageFilters::apply(obs_scene_get_source(entry.content), input.image);
    ObsPlacement::apply(entry.contentItem, input.placement, format);
    ObsAudioFilters::apply(audioSources(entry), input.audio);
    // Também nas fontes: uma fonte que aparece duas vezes na árvore (program e overlay, ou
    // camada) é somada direto pela libobs, com as mixagens dela, e não pela cena.
    for (obs_source_t *source : audioSources(entry))
        obs_source_set_audio_mixers(source, ProgramAudioMixes);
}

std::vector<obs_source_t *> ObsInputScenes::audioSources(const Entry &entry)
{
    std::vector<obs_source_t *> sources = layerSources(entry);
    if (entry.player) {
        for (obs_source_t *source : entry.player->sources())
            sources.push_back(source);
    }
    return sources;
}

void ObsInputScenes::fillScene(Entry &entry, const Input &input, const ObsSourceFactory &factory,
                               const VideoFormat &format) const
{
    entry.layers = factory.layersFor(input, format);
    for (const ObsLayer &layer : entry.layers)
        addLayer(entry.content, layer, format);
    entry.player = makePlayer(entry.content, input, factory, format);
}

std::unique_ptr<ObsSequencePlayer> ObsInputScenes::makePlayer(obs_scene_t *scene, const Input &input,
                                                              const ObsSourceFactory &factory,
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
    options.hardwareDecoding = factory.hardwareDecoding();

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

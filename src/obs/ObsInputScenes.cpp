#include "ObsInputScenes.h"

#include "ObsAudioFilters.h"
#include "ObsBrowserSource.h"
#include "ObsFrameFit.h"
#include "ObsImageFilters.h"
#include "ObsLayerStack.h"
#include "ObsLayout.h"
#include "ObsPlacement.h"
#include "ObsScaleFilter.h"
#include "ObsSignalProbe.h"
#include "ObsSourceRelease.h"
#include "ObsStreamSource.h"
#include "PluginInput.h"
#include "SlideDeck.h"
#include "StreamSource.h"

#include <QSize>

#include <utility>
#include <vector>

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
    m_pluginOutputs.adopt(input);
    const auto [it, inserted] = m_entries.insert_or_assign(input.id, buildScene(input, factory, format));
    Q_UNUSED(inserted)
    if (input.kind == InputKind::Plugin)
        applyPluginSource(it->second, input.id, format);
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
    m_pluginOutputs.adopt(input);
    // As fontes antigas saem antes de as novas abrirem (ObsSourceRelease): um stream só reabre a
    // porta depois de a fonte anterior soltá-la, e uma câmera nova abrindo (startRunning) enquanto
    // a antiga do mesmo aparelho para (stopRunning) derruba o app no CoreMediaIO.
    const auto oldHolders = ObsSourceRelease::watch(layerSources(entry));
    releaseSources(entry);
    ObsSourceRelease::waitUntilReleased(oldHolders);
    fillScene(entry, input, factory, format);
    if (input.kind == InputKind::Plugin)
        applyPluginSource(entry, input.id, format);
    applyOwnTabs(entry, input, format);
    setLayers(input.id, input.layers, format);
}

void ObsInputScenes::setFrame(InputId input, const QString &imageFile)
{
    Entry *entry = find(input);
    m_pluginOutputs.setFrame(input, entry ? entry->plugin : QString(), imageFile);
    if (entry)
        applyFrame(*entry, input);
}

// Com página, a imagem fica vazia: uma página transparente (lower third) não mostra o quadro
// antigo por baixo.
void ObsInputScenes::applyFrame(Entry &entry, InputId input) const
{
    const bool hasFrame = m_pluginOutputs.hasFrame(input);
    if (entry.layers.empty() || (!hasFrame && !entry.webPage.source))
        return;
    const QString file = entry.webPage.source ? QString() : m_pluginOutputs.frame(input);
    OBSDataAutoRelease settings = obs_data_create();
    obs_data_set_string(settings, "file", file.toUtf8().constData());
    obs_source_update(entry.layers.front().source, settings);
}

void ObsInputScenes::setWebPage(InputId input, const BrowserSource &page, const VideoFormat &format)
{
    Entry *entry = find(input);
    m_pluginOutputs.setPage(input, entry ? entry->plugin : QString(), page);
    if (entry)
        applyPluginSource(*entry, input, format);
}

void ObsInputScenes::applyPluginSource(Entry &entry, InputId input, const VideoFormat &format) const
{
    if (m_pluginOutputs.hasPage(input))
        showWebPage(entry, m_pluginOutputs.page(input),
                    QString::fromUtf8(obs_source_get_name(obs_scene_get_source(entry.outer))), format);
    else
        dropWebPage(entry);
    applyFrame(entry, input);
}

void ObsInputScenes::showWebPage(Entry &entry, const BrowserSource &page, const QString &name,
                                 const VideoFormat &format)
{
    entry.silentWebPage = !page.pageAudio;
    if (entry.webPage.source) {
        ObsBrowserSource::update(entry.webPage.source, page);
    } else {
        entry.webPage = {ObsBrowserSource::create(page, name + QStringLiteral(" · página")), LayerFit::Whole};
        entry.webPageItem = addLayer(entry.content, entry.webPage, format);
    }
    // A página do plugin soa como as outras fontes do input: só no Master, com o ganho da aba
    // Áudio e o mudo do input (♪ do cartão).
    if (obs_source_t *source = entry.webPage.source) {
        obs_source_set_audio_mixers(source, ProgramAudioMixes);
        ObsAudioFilters::apply({source}, entry.audio);
        applyMute(entry);
    }
}

void ObsInputScenes::dropWebPage(Entry &entry)
{
    if (!entry.webPage.source)
        return;
    if (entry.webPageItem)
        obs_sceneitem_remove(entry.webPageItem);
    entry.webPageItem = nullptr;
    entry.webPage = {};
}

void ObsInputScenes::reloadBrowser(InputId input)
{
    if (Entry *entry = find(input)) {
        for (obs_source_t *source : layerSources(*entry))
            ObsBrowserSource::reload(source);
    }
}

// Removido o input (ou trocada a prévia), a porta de um stream e a câmera ficam livres na volta
// (ObsSourceRelease): o input ou rascunho seguinte pode abrir a mesma sem derrubar o app.
void ObsInputScenes::remove(InputId input)
{
    m_pluginOutputs.forget(input);
    const auto it = m_entries.find(input);
    if (it == m_entries.end())
        return;
    const auto oldHolders = ObsSourceRelease::watch(layerSources(it->second));
    releaseSources(it->second);
    m_entries.erase(it);
    ObsSourceRelease::waitUntilReleased(oldHolders);
}

void ObsInputScenes::clear()
{
    std::vector<OBSWeakSourceAutoRelease> oldHolders;
    for (auto &[id, entry] : m_entries) {
        Q_UNUSED(id)
        for (auto &weak : ObsSourceRelease::watch(layerSources(entry)))
            oldHolders.push_back(std::move(weak));
        releaseSources(entry);
    }
    m_entries.clear();
    ObsSourceRelease::waitUntilReleased(oldHolders);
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

void ObsInputScenes::setFrameFit(InputId input, FrameFit fit, const VideoFormat &format)
{
    if (Entry *entry = find(input))
        ObsFrameFit::apply(entry->frameItem, fit, format);
}

void ObsInputScenes::setAudio(InputId input, const InputAudio &audio)
{
    if (Entry *entry = find(input)) {
        entry->audio = audio;
        ObsAudioFilters::apply(audioSources(*entry), audio);
    }
}

void ObsInputScenes::setMuted(InputId input, bool muted)
{
    if (Entry *entry = find(input)) {
        entry->muted = muted;
        applyMute(*entry);
    }
}

void ObsInputScenes::setStreamAudio(InputId input, bool receive)
{
    if (Entry *entry = find(input)) {
        entry->silentStream = !receive;
        applyMute(*entry);
    }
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

bool ObsInputScenes::pausesOffAir(InputId input) const
{
    const auto it = m_entries.find(input);
    return it != m_entries.end() && it->second.pausesOffAir;
}

obs_source_t *ObsInputScenes::sceneSource(InputId input) const
{
    const auto it = m_entries.find(input);
    return it != m_entries.end() ? obs_scene_get_source(it->second.outer) : nullptr;
}

obs_scene_t *ObsInputScenes::contentScene(InputId input) const
{
    const auto it = m_entries.find(input);
    return it != m_entries.end() ? it->second.content.Get() : nullptr;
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

void ObsInputScenes::setMediaLooping(InputId input, bool looping)
{
    const Entry *entry = find(input);
    obs_source_t *media = entry && !entry->player ? mediaSource(input) : nullptr;
    if (!media)
        return;
    OBSDataAutoRelease settings = obs_data_create();
    obs_data_set_bool(settings, "looping", looping);
    obs_source_update(media, settings);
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
    entry.webPage = {};
    entry.webPageItem = nullptr;
    entry.frameItem = nullptr;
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
    entry.audio = input.audio;
    ObsAudioFilters::apply(audioSources(entry), input.audio);
    // Também nas fontes: uma fonte que aparece duas vezes na árvore (program e overlay, ou
    // camada) é somada direto pela libobs, com as mixagens dela, e não pela cena.
    for (obs_source_t *source : audioSources(entry))
        obs_source_set_audio_mixers(source, ProgramAudioMixes);
    applyMute(entry);
}

// Calados por configuração, até no solo: o "Áudio da página" desligado (do Navegador ou da
// página do plugin) e o "Receber o áudio do stream" desligado (o Stream só tem a própria fonte de
// rede).
bool ObsInputScenes::isSilenced(const Entry &entry, obs_source_t *source)
{
    const bool silentPage = source == entry.webPage.source ? entry.silentWebPage
                                                           : entry.silentPage && ObsBrowserSource::isBrowser(source);
    return silentPage || entry.silentStream;
}

// Único dono do mudo das fontes do input: o mudo do input soma com os calados por configuração
// (isSilenced). O mudo da libobs vem depois dos filtros: o contador de sinal (ObsSignalProbe)
// continua vendo o som.
void ObsInputScenes::applyMute(const Entry &entry)
{
    for (obs_source_t *source : audioSources(entry))
        obs_source_set_muted(source, entry.muted || isSilenced(entry, source));
}

obs_source_t *ObsInputScenes::soloSource(InputId input) const
{
    const auto it = m_entries.find(input);
    if (it == m_entries.end())
        return nullptr;
    const Entry &entry = it->second;
    obs_source_t *current = entry.player ? entry.player->currentMediaSource() : nullptr;
    if (audible(entry, current)) // Lista: o item atual no momento do solo
        return current;
    const std::vector<obs_source_t *> sources = audibleSources(entry);
    return sources.empty() ? nullptr : sources.front();
}

std::vector<obs_source_t *> ObsInputScenes::meteredSources(InputId input) const
{
    const auto it = m_entries.find(input);
    return it == m_entries.end() ? std::vector<obs_source_t *>() : audibleSources(it->second);
}

// O critério único do solo e do medidor: fonte com som e não calada por configuração.
bool ObsInputScenes::audible(const Entry &entry, obs_source_t *source)
{
    return source && (obs_source_get_output_flags(source) & OBS_SOURCE_AUDIO) && !isSilenced(entry, source);
}

std::vector<obs_source_t *> ObsInputScenes::audibleSources(const Entry &entry)
{
    std::vector<obs_source_t *> sources = audioSources(entry);
    std::erase_if(sources, [&entry](obs_source_t *source) { return !audible(entry, source); });
    return sources;
}

std::vector<obs_source_t *> ObsInputScenes::audioSources(const Entry &entry)
{
    std::vector<obs_source_t *> sources = layerSources(entry);
    if (entry.player) {
        for (obs_source_t *source : entry.player->sources())
            sources.push_back(source);
    }
    if (entry.webPage.source)
        sources.push_back(entry.webPage.source);
    return sources;
}

void ObsInputScenes::fillScene(Entry &entry, const Input &input, const ObsSourceFactory &factory,
                               const VideoFormat &format) const
{
    entry.plugin = input.kind == InputKind::Plugin ? PluginInput::pluginOf(input) : QString();
    const bool browser = input.kind == InputKind::Browser;
    const BrowserSource page = browser ? BrowserSource::fromSettings(input.settings) : BrowserSource();
    entry.pausesOffAir = browser && page.stopOffAir;
    entry.muted = input.muted;
    entry.silentPage = browser && !page.pageAudio;
    entry.silentStream = input.kind == InputKind::Stream && !StreamSource::fromSettings(input.settings).receiveAudio;
    entry.layers = factory.layersFor(input, format);
    for (const ObsLayer &layer : entry.layers) {
        obs_sceneitem_t *item = addLayer(entry.content, layer, format);
        if (layer.fit == LayerFit::Frame)
            entry.frameItem = item;
    }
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

obs_sceneitem_t *ObsInputScenes::addLayer(obs_scene_t *scene, const ObsLayer &layer, const VideoFormat &format)
{
    if (!layer.source)
        return nullptr;

    obs_sceneitem_t *item = obs_scene_add(scene, layer.source);
    switch (layer.fit) {
    case LayerFit::Fill: ObsLayout::fitInto(item, format, 0.0f, OBS_BOUNDS_STRETCH); break;
    case LayerFit::Contain: ObsLayout::fitInto(item, format, ObsLayout::SafeMargin, OBS_BOUNDS_SCALE_INNER); break;
    case LayerFit::TopRight: ObsLayout::pinTopRight(item, format); break;
    case LayerFit::Whole: ObsLayout::fitInto(item, format, 0.0f, OBS_BOUNDS_SCALE_INNER); break;
    case LayerFit::Frame: ObsFrameFit::apply(item, layer.frame, format); break;
    }
    return item;
}

// Junta os itens (com referência) e só remove depois de soltar a trava da cena: soltar um item
// com textura (filtro de escala) entra no contexto gráfico, e a thread gráfica, que o segura ao
// desenhar, espera a trava da cena. Remover dentro do obs_scene_enum_items travava as duas.
void ObsInputScenes::removeAllItems(obs_scene_t *scene)
{
    std::vector<obs_sceneitem_t *> items;
    obs_scene_enum_items(
        scene,
        [](obs_scene_t *, obs_sceneitem_t *item, void *param) {
            obs_sceneitem_addref(item);
            static_cast<std::vector<obs_sceneitem_t *> *>(param)->push_back(item);
            return true;
        },
        &items);
    for (obs_sceneitem_t *item : items) {
        obs_sceneitem_remove(item);
        obs_sceneitem_release(item);
    }
}

} // namespace take

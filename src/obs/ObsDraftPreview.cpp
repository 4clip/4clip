#include "ObsDraftPreview.h"

#include "Logging.h"
#include "ObsDeviceGate.h"

namespace fourclip {

namespace {

// Id do rascunho dentro do ObsInputScenes da prévia (separado do projeto, não colide).
constexpr InputId DraftId = 1;

bool silenceItem(obs_scene_t *, obs_sceneitem_t *item, void *)
{
    obs_source_t *source = obs_sceneitem_get_source(item);
    obs_source_set_muted(source, true);
    obs_source_set_monitoring_enabled(source, false);
    if (obs_scene_t *nested = obs_scene_from_source(source))
        obs_scene_enum_items(nested, silenceItem, nullptr);
    return true;
}

constexpr const char *UpdateSignal = "update";

void restartUpdatedMedia(void *, calldata_t *data)
{
    obs_source_media_restart(static_cast<obs_source_t *>(calldata_ptr(data, "source")));
}

void collectMedia(obs_source_t *, obs_source_t *child, void *param)
{
    if (obs_source_get_output_flags(child) & OBS_SOURCE_CONTROLLABLE_MEDIA)
        static_cast<std::vector<obs_source_t *> *>(param)->push_back(child);
}

} // namespace

ObsDraftPreview::ObsDraftPreview(const std::unique_ptr<ObsSourceFactory> &factory, ObsDisplays &displays)
    : m_factory(factory)
    , m_displays(displays)
{
    // Posição de sequência e erros do rascunho não são do projeto: não vão para os cartões
    // nem para a faixa de erro da janela principal.
    m_scenes.setCallbacks([](InputId, int, int) {},
                          [](const QString &message) { qCWarning(lcEngine) << "Prévia do rascunho:" << message; });
}

ObsDraftPreview::~ObsDraftPreview()
{
    clear();
}

void ObsDraftPreview::show(const Input &draft, const VideoFormat &format)
{
    clear();
    m_scenes.add(previewInput(draft), *m_factory, format);
    m_showing = true;
    silence(obs_scene_from_source(source()));
    obs_source_inc_showing(source());
    // O stream já começa ao ser criado: recomeçar abriria a conexão (ou a porta) de novo.
    if (draft.kind != InputKind::Stream) {
        followMediaUpdates();
        startMedia();
    }
    m_displays.setDraft(source());
}

// Os displays soltam a cena antes: a câmera só fecha quando ninguém mais a segura. O
// dec_showing faz par com o inc_showing de show.
void ObsDraftPreview::clear()
{
    m_displays.setDraft(nullptr);
    for (obs_source_t *media : m_media)
        signal_handler_disconnect(obs_source_get_signal_handler(media), UpdateSignal, restartUpdatedMedia, nullptr);
    m_media.clear();
    if (obs_source_t *scene = source())
        obs_source_dec_showing(scene);
    m_scenes.clear();
    m_showing = false;
}

obs_source_t *ObsDraftPreview::source() const
{
    return m_showing ? m_scenes.sceneSource(DraftId) : nullptr;
}

obs_source_t *ObsDraftPreview::mediaSource() const
{
    return m_showing ? m_scenes.mediaSource(DraftId) : nullptr;
}

obs_source_t *ObsDraftPreview::probedSource() const
{
    if (!m_showing)
        return nullptr;
    const auto probed = m_scenes.probedSources();
    return probed.empty() ? nullptr : probed.front().second;
}

// O rascunho como um input sozinho: sem camadas (as cenas dos outros inputs não estão aqui),
// sem gatilhos e sem som. Vídeo em loop, para a prévia não parar no último quadro.
Input ObsDraftPreview::previewInput(const Input &draft)
{
    Input input = ObsDeviceGate::filter(draft);
    input.id = DraftId;
    input.layers.clear();
    input.triggers.clear();
    input.audio = {};
    input.muted = true;
    if (input.kind == InputKind::Video)
        input.settings.insert(QStringLiteral("loop"), true);
    return input;
}

void ObsDraftPreview::silence(obs_scene_t *scene)
{
    if (scene)
        obs_scene_enum_items(scene, silenceItem, nullptr);
}

// A cena da prévia fica "showing" (inc_showing, visão auxiliar) mas nunca "active": não vai a
// um canal de saída, então não entra na mixagem nem nas saídas. O ffmpeg_source só começa a
// tocar se estiver showing, e com "restart_on_activate" (padrão da fábrica) só começa ao ficar
// active, o que aqui não acontece: por isso o restart explícito, depois do inc_showing.
void ObsDraftPreview::startMedia()
{
    if (obs_source_t *media = m_scenes.mediaSource(DraftId))
        obs_source_media_restart(media);
}

// A libobs aplica obs_source_update só no tick seguinte, depois das ações de mídia: o restart
// que a Lista pede ao mostrar um item chegaria antes do arquivo novo e o vídeo ficaria parado
// (no ar a fonte está ativa e começa sozinha no update). Na prévia, cada update aplicado
// recomeça a mídia.
void ObsDraftPreview::followMediaUpdates()
{
    obs_source_enum_full_tree(source(), collectMedia, &m_media);
    for (obs_source_t *media : m_media)
        signal_handler_connect(obs_source_get_signal_handler(media), UpdateSignal, restartUpdatedMedia, nullptr);
}

} // namespace fourclip

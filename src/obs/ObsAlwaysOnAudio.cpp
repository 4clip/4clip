#include "ObsAlwaysOnAudio.h"

#include "AudioMixes.h"
#include "Logging.h"
#include "ObsInputScenes.h"

#include <algorithm>

namespace fourclip {

namespace {

// Canal de saída da cena "Sempre ligado": depois dos canais do mixer (10–25) e da escuta de
// aparelhos (40–45), antes do fim (MAX_CHANNELS = 64).
constexpr uint32_t AlwaysOnChannel = 48;
const char *const RestartSetting = "restart_on_activate";

bool isMedia(obs_source_t *source)
{
    return obs_source_get_output_flags(source) & OBS_SOURCE_CONTROLLABLE_MEDIA;
}

// O vídeo único do input (input Vídeo). Lista tem um por item e o ObsSequencePlayer cuida de
// quando cada um toca: aí o recomeço não é mexido.
obs_source_t *singleMedia(const std::vector<obs_source_t *> &sources)
{
    obs_source_t *found = nullptr;
    for (obs_source_t *source : sources) {
        if (!isMedia(source))
            continue;
        if (found)
            return nullptr;
        found = source;
    }
    return found;
}

} // namespace

ObsAlwaysOnAudio::ObsAlwaysOnAudio(const ObsInputScenes &scenes)
    : m_scenes(scenes)
    , m_scene(obs_scene_create_private("4clip · sempre ligados"))
{
    // Como as cenas dos inputs: o som dos inputs vai só para o Master.
    obs_source_set_audio_mixers(obs_scene_get_source(m_scene), AudioMixes::MasterOnly);
}

ObsAlwaysOnAudio::~ObsAlwaysOnAudio()
{
    if (m_shown)
        obs_set_output_source(AlwaysOnChannel, nullptr);
}

void ObsAlwaysOnAudio::setAlwaysOn(InputId input, bool on)
{
    if (on == m_inputs.contains(input))
        return;
    if (on) {
        m_inputs.insert(input);
        attach(input);
    } else {
        detach(input);
        m_inputs.remove(input);
    }
    showScene();
    qCInfo(lcEngine) << "Som sempre ligado do input" << input << (on ? "ligado" : "desligado");
}

void ObsAlwaysOnAudio::clear()
{
    release(NoInput);
    m_inputs.clear();
    showScene();
}

void ObsAlwaysOnAudio::release(InputId input)
{
    for (const InputId each : std::as_const(m_inputs)) {
        if (input == NoInput || input == each)
            detach(each);
    }
}

void ObsAlwaysOnAudio::restore()
{
    for (const InputId input : std::as_const(m_inputs)) {
        if (!m_items.contains(input))
            attach(input);
    }
    showScene();
}

void ObsAlwaysOnAudio::forget(InputId input)
{
    detach(input);
    m_inputs.remove(input);
    showScene();
}

void ObsAlwaysOnAudio::attach(InputId input)
{
    const std::vector<obs_source_t *> sources = m_scenes.meteredSources(input);
    // Antes de entrar na cena (que ativa a fonte): ativar não pode dar play sozinho.
    if (obs_source_t *media = singleMedia(sources))
        setRestartOnActivate(media, false);
    std::vector<obs_sceneitem_t *> items;
    for (obs_source_t *source : sources) {
        obs_sceneitem_t *item = obs_scene_add(m_scene, source);
        if (!item)
            continue;
        vec2 nothing;
        vec2_zero(&nothing);
        obs_sceneitem_set_scale(item, &nothing); // só o som: nada aparece por cima do program
        items.push_back(item);
    }
    m_items[input] = items;
}

void ObsAlwaysOnAudio::detach(InputId input)
{
    const auto found = m_items.find(input);
    if (found == m_items.end())
        return;
    for (obs_sceneitem_t *item : found->second)
        obs_sceneitem_remove(item);
    m_items.erase(found);
    // De volta ao "Segue o vídeo": o vídeo recomeça ao entrar no ar, como no vMix.
    if (obs_source_t *media = singleMedia(m_scenes.meteredSources(input)))
        setRestartOnActivate(media, true);
}

void ObsAlwaysOnAudio::showScene()
{
    const bool show = !m_inputs.isEmpty();
    if (show == m_shown)
        return;
    m_shown = show;
    obs_set_output_source(AlwaysOnChannel, show ? obs_scene_get_source(m_scene) : nullptr);
}

void ObsAlwaysOnAudio::setRestartOnActivate(obs_source_t *source, bool restart)
{
    OBSDataAutoRelease settings = obs_data_create();
    obs_data_set_bool(settings, RestartSetting, restart);
    obs_source_update(source, settings);
}

} // namespace fourclip

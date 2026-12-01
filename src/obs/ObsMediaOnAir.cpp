#include "ObsMediaOnAir.h"

#include "Logging.h"
#include "ObsInputScenes.h"

namespace fourclip {

namespace {

constexpr const char *ActivateSignal = "activate";
constexpr const char *DeactivateSignal = "deactivate";

} // namespace

ObsMediaOnAir::ObsMediaOnAir(const ObsInputScenes &scenes)
    : m_scenes(scenes)
{
}

ObsMediaOnAir::~ObsMediaOnAir()
{
    while (!m_watched.empty())
        unwatch(m_watched.begin()->first);
}

void ObsMediaOnAir::watch(InputId input)
{
    obs_source_t *scene = m_scenes.sceneSource(input);
    if (!scene || m_watched.contains(input))
        return;
    signal_handler_t *handler = obs_source_get_signal_handler(scene);
    signal_handler_connect(handler, ActivateSignal, onActivate, this);
    signal_handler_connect(handler, DeactivateSignal, onDeactivate, this);
    m_watched.emplace(input, scene);
}

void ObsMediaOnAir::unwatch(InputId input)
{
    const auto found = m_watched.find(input);
    if (found == m_watched.end())
        return;
    signal_handler_t *handler = obs_source_get_signal_handler(found->second);
    signal_handler_disconnect(handler, ActivateSignal, onActivate, this);
    signal_handler_disconnect(handler, DeactivateSignal, onDeactivate, this);
    m_watched.erase(found);
}

void ObsMediaOnAir::onActivate(void *data, calldata_t *params)
{
    static_cast<ObsMediaOnAir *>(data)->post(params);
}

void ObsMediaOnAir::onDeactivate(void *data, calldata_t *params)
{
    static_cast<ObsMediaOnAir *>(data)->post(params);
}

// Só o endereço atravessa a thread: a cena é procurada de novo entre as vigiadas, do lado do Qt.
void ObsMediaOnAir::post(calldata_t *params)
{
    const void *scene = calldata_ptr(params, "source");
    QMetaObject::invokeMethod(&m_context, [this, scene] { changed(scene); }, Qt::QueuedConnection);
}

void ObsMediaOnAir::changed(const void *scene)
{
    for (const auto &[input, watched] : m_watched) {
        if (watched != scene)
            continue;
        obs_source_t *media = m_scenes.mediaSource(input);
        if (!media)
            return;
        // O estado de agora decide (um corte de ida e volta rápido chega como dois sinais).
        const bool onAir = obs_source_active(watched);
        qCDebug(lcEngine) << "Mídia do input" << input << (onAir ? "entrou no ar" : "saiu do ar");
        if (onAir)
            enterAir(media);
        else if (obs_source_media_get_state(media) == OBS_MEDIA_STATE_PLAYING)
            obs_source_media_play_pause(media, true); // guarda o ponto: volta ao ar de onde parou
        return;
    }
}

void ObsMediaOnAir::enterAir(obs_source_t *media)
{
    switch (obs_source_media_get_state(media)) {
    case OBS_MEDIA_STATE_PLAYING:
    case OBS_MEDIA_STATE_OPENING:
    case OBS_MEDIA_STATE_BUFFERING: return; // já tocava pelo ▶: segue de onde está
    case OBS_MEDIA_STATE_PAUSED: obs_source_media_play_pause(media, false); return;
    default: obs_source_media_restart(media); return;
    }
}

} // namespace fourclip

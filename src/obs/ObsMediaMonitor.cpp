#include "ObsMediaMonitor.h"

#include <algorithm>
#include <limits>

namespace fourclip {

namespace {

MediaState toMediaState(obs_media_state state)
{
    switch (state) {
    case OBS_MEDIA_STATE_PLAYING:
    case OBS_MEDIA_STATE_OPENING:
    case OBS_MEDIA_STATE_BUFFERING: return MediaState::Playing;
    case OBS_MEDIA_STATE_PAUSED: return MediaState::Paused;
    case OBS_MEDIA_STATE_STOPPED:
    case OBS_MEDIA_STATE_ERROR: return MediaState::Stopped;
    case OBS_MEDIA_STATE_ENDED: return MediaState::Ended;
    case OBS_MEDIA_STATE_NONE: break;
    }
    return MediaState::None;
}

// libobs fala em int64 ms; o contrato do motor em int (24 dias bastam para qualquer mídia).
int clampToInt(int64_t ms)
{
    return int(std::clamp<int64_t>(ms, 0, std::numeric_limits<int>::max()));
}

} // namespace

std::vector<ObsMediaMonitor::Report> ObsMediaMonitor::poll(
    const std::vector<std::pair<InputId, obs_source_t *>> &sources)
{
    std::vector<Report> reports;
    reports.reserve(sources.size());
    QSet<InputId> withMedia;
    for (const auto &[input, source] : sources) {
        withMedia.insert(input);
        reports.push_back({input, clampToInt(obs_source_media_get_time(source)),
                           clampToInt(obs_source_media_get_duration(source)),
                           toMediaState(obs_source_media_get_state(source))});
    }
    for (InputId input : std::as_const(m_withMedia)) {
        if (!withMedia.contains(input))
            reports.push_back({input, 0, 0, MediaState::None});
    }
    m_withMedia = withMedia;
    return reports;
}

void ObsMediaMonitor::command(obs_source_t *source, MediaCommand command)
{
    switch (command) {
    case MediaCommand::PlayPause: {
        // Parada, no fim ou nunca tocada (vídeo "Sempre ligado" ou fora do ar, que não começa ao
        // ativar), "tocar" começa do início (como o botão do OBS).
        const obs_media_state state = obs_source_media_get_state(source);
        if (state == OBS_MEDIA_STATE_STOPPED || state == OBS_MEDIA_STATE_ENDED || state == OBS_MEDIA_STATE_NONE)
            obs_source_media_restart(source);
        else
            obs_source_media_play_pause(source, state == OBS_MEDIA_STATE_PLAYING);
        break;
    }
    case MediaCommand::Restart: obs_source_media_restart(source); break;
    case MediaCommand::Stop: obs_source_media_stop(source); break;
    }
}

void ObsMediaMonitor::seek(obs_source_t *source, int positionMs)
{
    obs_source_media_set_time(source, std::max(positionMs, 0));
}

} // namespace fourclip

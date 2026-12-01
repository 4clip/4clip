#include "ObsMediaResume.h"

#include "ObsInputScenes.h"

#include <obs.hpp>

#include <utility>

namespace fourclip {

namespace {

const char *const RestartSetting = "restart_on_activate";

} // namespace

ObsMediaResume::ObsMediaResume(const ObsInputScenes &scenes)
    : m_scenes(scenes)
    , m_onAir(scenes)
{
}

void ObsMediaResume::follow(const Input &input)
{
    if (input.kind != InputKind::Video) {
        forget(input.id);
        return;
    }
    m_videos.insert(input.id);
    apply(input.id);
}

void ObsMediaResume::reapply(InputId input)
{
    if (m_videos.contains(input))
        apply(input);
}

void ObsMediaResume::forget(InputId input)
{
    m_onAir.unwatch(input);
    m_videos.remove(input);
}

void ObsMediaResume::clear()
{
    for (const InputId input : std::as_const(m_videos))
        m_onAir.unwatch(input);
    m_videos.clear();
}

// Trocar só o recomeço não reabre o arquivo (a libobs só reabre se o arquivo ou a decodificação
// mudam): parado continua parado, tocando continua tocando.
void ObsMediaResume::apply(InputId input)
{
    obs_source_t *media = m_scenes.mediaSource(input);
    if (!media)
        return;
    OBSDataAutoRelease settings = obs_data_create();
    obs_data_set_bool(settings, RestartSetting, false);
    obs_source_update(media, settings);
    m_onAir.unwatch(input); // a cena pode ser outra depois de refeita
    m_onAir.watch(input);
}

} // namespace fourclip

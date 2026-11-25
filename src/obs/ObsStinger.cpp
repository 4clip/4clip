#include "ObsStinger.h"

#include "AudioMixes.h"

#include <algorithm>
#include <cstring>

namespace fourclip {

namespace {

constexpr const char *StingerType = "obs_stinger_transition";
constexpr const char *MediaType = "ffmpeg_source";
constexpr int TimingMilliseconds = 0; // "tp_type" do stinger: 0 = tempo em ms, 1 = quadro
constexpr int PercentScale = 100;

struct MediaSearch
{
    obs_source_t *stinger = nullptr;
    OBSSourceAutoRelease media;
};

// A árvore do stinger tem também as cenas A e B da transição: só o ffmpeg_source filho direto
// é o vídeo dele. A referência é pega dentro da busca: fora dela o filho não tem dono do lado
// do 4clip.
void findMedia(obs_source_t *parent, obs_source_t *child, void *param)
{
    auto *search = static_cast<MediaSearch *>(param);
    if (parent == search->stinger && std::strcmp(obs_source_get_unversioned_id(child), MediaType) == 0)
        search->media = obs_source_get_ref(child);
}

OBSDataAutoRelease stingerSettings(const QString &videoPath, int cutPointMs)
{
    OBSDataAutoRelease settings = obs_data_create();
    obs_data_set_string(settings, "path", videoPath.toUtf8().constData());
    obs_data_set_int(settings, "tp_type", TimingMilliseconds);
    obs_data_set_int(settings, "transition_point", cutPointMs);
    return settings;
}

} // namespace

ObsStinger::ObsStinger(const QString &videoPath, int cutPointMs)
{
    OBSDataAutoRelease settings = stingerSettings(videoPath, cutPointMs);
    m_transition = obs_source_create_private(StingerType, "4clip · stinger", settings);
    m_opening.start();
}

ObsStinger::~ObsStinger() = default;

ObsStinger::State ObsStinger::prepare(const QString &audioPath)
{
    if (!m_transition)
        return State::Failed;
    setTrack(audioPath);
    const OBSSourceAutoRelease video = media();
    if (!video || obs_source_media_get_duration(video) <= 0)
        return m_opening.hasExpired(OpenTimeoutMs) ? State::Failed : State::Opening;
    // O stinger soma o som do vídeo em todas as mixagens em que o vídeo está, e uma transição
    // não tem mixagens próprias (a libobs ignora obs_source_set_audio_mixers nela).
    obs_source_set_audio_mixers(video, AudioMixes::MasterOnly);
    return State::Ready;
}

void ObsStinger::restartTrack() const
{
    if (m_track)
        obs_source_media_restart(m_track);
}

int ObsStinger::cutPointMs(const StingerSettings &settings, int videoDurationMs)
{
    const StingerSettings valid = settings.normalized();
    const int point = valid.cutPointUnit == CutPointUnit::Percent
                          ? static_cast<int>(static_cast<qint64>(videoDurationMs) * valid.cutPoint / PercentScale)
                          : valid.cutPoint;
    return std::clamp(point, 0, std::max(videoDurationMs, 0));
}

OBSSourceAutoRelease ObsStinger::media() const
{
    MediaSearch search{m_transition, nullptr};
    obs_source_enum_full_tree(m_transition, findMedia, &search);
    return std::move(search.media);
}

void ObsStinger::setTrack(const QString &audioPath)
{
    if (audioPath == m_trackPath)
        return;
    m_trackPath = audioPath;
    m_trackScene = nullptr;
    m_track = nullptr;
    if (audioPath.isEmpty())
        return;
    OBSDataAutoRelease settings = obs_data_create();
    obs_data_set_bool(settings, "is_local_file", true);
    obs_data_set_string(settings, "local_file", audioPath.toUtf8().constData());
    obs_data_set_bool(settings, "looping", false);
    obs_data_set_bool(settings, "restart_on_activate", true); // toca do começo ao entrar no ar
    m_track = obs_source_create_private(MediaType, "4clip · trilha do stinger", settings);
    if (!m_track)
        return;
    obs_source_set_audio_mixers(m_track, AudioMixes::MasterOnly);
    m_trackScene = soundOnlyScene(m_track);
}

// Cena com a fonte em escala 0: o som toca, a capa ou o vídeo do arquivo não aparecem.
OBSSourceAutoRelease ObsStinger::soundOnlyScene(obs_source_t *source)
{
    obs_scene_t *scene = obs_scene_create_private("4clip · cena da trilha do stinger");
    obs_sceneitem_t *item = obs_scene_add(scene, source);
    vec2 hidden;
    vec2_zero(&hidden);
    obs_sceneitem_set_scale(item, &hidden);
    OBSSourceAutoRelease result = obs_source_get_ref(obs_scene_get_source(scene));
    obs_scene_release(scene);
    return result;
}

} // namespace fourclip

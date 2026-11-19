#include "ObsStinger.h"

#include "AudioMixes.h"

#include <algorithm>
#include <cstring>

namespace take {

namespace {

constexpr const char *StingerType = "obs_stinger_transition";
constexpr const char *MediaType = "ffmpeg_source";
constexpr int TimingMilliseconds = 0; // "tp_type" do stinger: 0 = tempo em ms, 1 = quadro
constexpr int PercentScale = 100;

struct MediaSearch
{
    obs_source_t *stinger = nullptr;
    obs_source_t *media = nullptr;
};

// A árvore do stinger tem também as cenas A e B da transição: só o ffmpeg_source filho direto
// é o vídeo dele.
void findMedia(obs_source_t *parent, obs_source_t *child, void *param)
{
    auto *search = static_cast<MediaSearch *>(param);
    if (parent == search->stinger && std::strcmp(obs_source_get_unversioned_id(child), MediaType) == 0)
        search->media = child;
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

ObsStinger::ObsStinger(const QString &videoPath)
    : m_videoPath(videoPath)
{
    OBSDataAutoRelease settings = stingerSettings(videoPath, m_appliedCutPointMs);
    m_transition = obs_source_create_private(StingerType, "Take · stinger", settings);
    m_opening.start();
}

ObsStinger::~ObsStinger() = default;

ObsStinger::State ObsStinger::prepare(const StingerSettings &settings)
{
    if (!m_transition)
        return State::Failed;
    setTrack(settings.audioPath);
    const int openDurationMs = updatePending() ? 0 : mediaDurationMs();
    if (openDurationMs <= 0)
        return m_opening.hasExpired(OpenTimeoutMs) ? State::Failed : State::Opening;
    m_videoDurationMs = openDurationMs;

    const int wanted = cutPointMs(settings, m_videoDurationMs);
    if (wanted == m_appliedCutPointMs) {
        keepSoundOnMaster();
        return State::Ready;
    }
    applyCutPoint(wanted); // recria o vídeo: espera abrir de novo
    return State::Opening;
}

int ObsStinger::cutPointMs(const StingerSettings &settings, int videoDurationMs)
{
    const StingerSettings valid = settings.normalized();
    const int point = valid.cutPointUnit == CutPointUnit::Percent
                          ? static_cast<int>(static_cast<qint64>(videoDurationMs) * valid.cutPoint / PercentScale)
                          : valid.cutPoint;
    return std::clamp(point, 0, std::max(videoDurationMs, 0));
}

obs_source_t *ObsStinger::media() const
{
    MediaSearch search{m_transition, nullptr};
    obs_source_enum_full_tree(m_transition, findMedia, &search);
    return search.media;
}

int ObsStinger::mediaDurationMs() const
{
    obs_source_t *video = media();
    if (!video)
        return 0;
    return static_cast<int>(obs_source_media_get_duration(video));
}

// O stinger soma o som do vídeo em todas as mixagens em que o vídeo está, e uma transição não
// tem mixagens próprias (a libobs ignora obs_source_set_audio_mixers nela). Então quem só tem o
// Master é o vídeo, recriado a cada update.
void ObsStinger::keepSoundOnMaster() const
{
    if (obs_source_t *video = media())
        obs_source_set_audio_mixers(video, AudioMixes::MasterOnly);
}

// A libobs adia o update de fontes com vídeo para o próximo quadro: até lá o vídeo antigo ainda
// está lá (com a duração já conhecida), mas o ponto de corte não. O vídeo novo é outra fonte.
bool ObsStinger::updatePending() const
{
    obs_source_t *video = media();
    return !m_replacedMediaUuid.isEmpty() && (!video || m_replacedMediaUuid == obs_source_get_uuid(video));
}

void ObsStinger::applyCutPoint(int cutPointMs)
{
    obs_source_t *video = media();
    m_replacedMediaUuid = video ? QByteArray(obs_source_get_uuid(video)) : QByteArray();
    OBSDataAutoRelease settings = stingerSettings(m_videoPath, cutPointMs);
    obs_source_update(m_transition, settings);
    m_appliedCutPointMs = cutPointMs;
    m_opening.start();
}

void ObsStinger::setTrack(const QString &audioPath)
{
    if (audioPath == m_trackPath)
        return;
    m_trackPath = audioPath;
    m_track = nullptr;
    if (audioPath.isEmpty())
        return;
    OBSDataAutoRelease settings = obs_data_create();
    obs_data_set_bool(settings, "is_local_file", true);
    obs_data_set_string(settings, "local_file", audioPath.toUtf8().constData());
    obs_data_set_bool(settings, "looping", false);
    obs_data_set_bool(settings, "restart_on_activate", true); // toca do começo ao entrar no ar
    m_track = obs_source_create_private(MediaType, "Take · trilha do stinger", settings);
    if (m_track)
        obs_source_set_audio_mixers(m_track, AudioMixes::MasterOnly);
}

} // namespace take

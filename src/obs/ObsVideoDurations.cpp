#include "ObsVideoDurations.h"

#include <QFileInfo>

namespace fourclip {

ObsVideoDurations::Probe ObsVideoDurations::probe(const QString &path)
{
    const Stamp stamp = stampOf(path);
    if (stamp.size < 0)
        return {ObsStinger::State::Failed, 0};
    Entry &found = entry(path, stamp);
    if (found.state == ObsStinger::State::Opening)
        poll(found);
    return {found.state, found.durationMs};
}

void ObsVideoDurations::markFailed(const QString &path)
{
    const Stamp stamp = stampOf(path);
    if (stamp.size < 0)
        return;
    Entry &found = entry(path, stamp);
    found.state = ObsStinger::State::Failed;
    found.media = nullptr;
}

std::optional<int> ObsVideoDurations::knownDurationMs(const QString &path) const
{
    const auto found = m_entries.find(path);
    if (found == m_entries.end() || found->second.state != ObsStinger::State::Ready
        || !(found->second.stamp == stampOf(path)))
        return std::nullopt;
    return found->second.durationMs;
}

void ObsVideoDurations::forgetOpening(const QString &path)
{
    const auto found = m_entries.find(path);
    if (found != m_entries.end() && found->second.state == ObsStinger::State::Opening)
        m_entries.erase(found);
}

ObsVideoDurations::Stamp ObsVideoDurations::stampOf(const QString &path)
{
    const QFileInfo info(path);
    if (path.isEmpty() || !info.isFile())
        return {};
    return {info.lastModified(), info.size()};
}

// Entrada do arquivo como ele está agora: se mudou no disco, começa de novo.
ObsVideoDurations::Entry &ObsVideoDurations::entry(const QString &path, const Stamp &stamp)
{
    Entry &found = m_entries[path];
    if (found.stamp == stamp && (found.media || found.state != ObsStinger::State::Opening))
        return found;
    found = Entry{};
    found.stamp = stamp;
    OBSDataAutoRelease settings = obs_data_create();
    obs_data_set_bool(settings, "is_local_file", true);
    obs_data_set_string(settings, "local_file", path.toUtf8().constData());
    obs_data_set_bool(settings, "looping", false);
    found.media = obs_source_create_private("ffmpeg_source", "4clip · duração do stinger", settings);
    found.opening.start();
    if (!found.media)
        found.state = ObsStinger::State::Failed;
    return found;
}

void ObsVideoDurations::poll(Entry &entry)
{
    const qint64 durationMs = obs_source_media_get_duration(entry.media);
    if (durationMs > 0) {
        entry.state = ObsStinger::State::Ready;
        entry.durationMs = static_cast<int>(durationMs);
    } else if (obs_source_media_get_state(entry.media) == OBS_MEDIA_STATE_ERROR
               || entry.opening.hasExpired(ObsStinger::OpenTimeoutMs)) {
        entry.state = ObsStinger::State::Failed;
    } else {
        return;
    }
    entry.media = nullptr;
}

} // namespace fourclip

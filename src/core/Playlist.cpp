#include "Playlist.h"

#include "RundownTime.h"

#include <algorithm>

namespace fourclip {

namespace {

constexpr int MsPerSecond = 1000;

QVariantMap entryToMap(const PlaylistEntry &entry)
{
    QVariantMap map{
        {QStringLiteral("input"), entry.input},
        {QStringLiteral("durationMs"), entry.durationMs},
    };
    if (entry.autoDuration)
        map.insert(QStringLiteral("auto"), true);
    return map;
}

PlaylistEntry entryFromMap(const QVariantMap &map)
{
    const int duration = map.value(QStringLiteral("durationMs"), Playlist::DefaultDurationMs).toInt();
    return {map.value(QStringLiteral("input"), NoInput).toInt(), Playlist::clampDuration(duration),
            map.value(QStringLiteral("auto"), false).toBool()};
}

} // namespace

int PlaylistEntry::effectiveDurationMs(int mediaDurationMs) const
{
    if (autoDuration && mediaDurationMs > 0)
        return Playlist::clampDuration(mediaDurationMs);
    return durationMs;
}

int Playlist::nextIndex(int index) const
{
    if (entries.isEmpty())
        return -1;
    if (index + 1 < entries.size())
        return std::max(0, index + 1);
    return loop ? 0 : -1;
}

int Playlist::indexAfterMove(int index, int from, int to)
{
    if (index < 0)
        return index;
    if (index == from)
        return to;
    if (from < index && to >= index)
        return index - 1;
    if (from > index && to <= index)
        return index + 1;
    return index;
}

int Playlist::clampDuration(int ms)
{
    return std::clamp(ms, MinDurationMs, MaxDurationMs);
}

int Playlist::parseDurationMs(const QString &text)
{
    const QString trimmed = text.trimmed();
    if (trimmed.contains(QLatin1Char(':'))) {
        const int ms = RundownTime::parseDurationMs(trimmed);
        return ms < 0 ? -1 : clampDuration(ms);
    }
    bool ok = false;
    const int seconds = trimmed.toInt(&ok);
    if (!ok || seconds < 0)
        return -1;
    return clampDuration(std::min(seconds, MaxDurationMs / MsPerSecond) * MsPerSecond);
}

QVariantMap Playlist::toMap() const
{
    QVariantList list;
    for (const PlaylistEntry &entry : entries)
        list.append(entryToMap(entry));
    return {
        {QStringLiteral("entries"), list},
        {QStringLiteral("transition"), transition},
        {QStringLiteral("loop"), loop},
    };
}

Playlist Playlist::fromMap(const QVariantMap &map)
{
    Playlist playlist;
    for (const QVariant &value : map.value(QStringLiteral("entries")).toList()) {
        if (playlist.entries.size() >= MaxEntries)
            break;
        playlist.entries.append(entryFromMap(value.toMap()));
    }
    playlist.transition = map.value(QStringLiteral("transition")).toString();
    playlist.loop = map.value(QStringLiteral("loop"), true).toBool();
    return playlist;
}

} // namespace fourclip

#include "MultiCorderSettings.h"

#include "MediaItem.h"

#include <QSet>

#include <algorithm>

namespace fourclip {

namespace {

const QString IsoInputsKey = QStringLiteral("isoInputs");
const QString IsoQualityKey = QStringLiteral("isoQuality");
const QString IsoWithRecordingKey = QStringLiteral("isoWithRecording");
const QString ReplayEnabledKey = QStringLiteral("replayEnabled");
const QString ReplaySecondsKey = QStringLiteral("replaySeconds");
const QLatin1String SameAsProgramName("program");
const QLatin1String ProResProxyName("proresProxy");

QList<InputId> idsFrom(const QVariant &value)
{
    QList<InputId> ids;
    for (const QVariant &item : value.toList()) {
        bool ok = false;
        const InputId id = item.toInt(&ok);
        if (ok && id != NoInput && !ids.contains(id))
            ids.append(id);
    }
    return ids;
}

QVariantList idsTo(const QList<InputId> &ids)
{
    QVariantList list;
    for (InputId id : ids)
        list.append(id);
    return list;
}

} // namespace

IsoContent MultiCorderSettings::contentOf(const Input &input)
{
    if (input.kind != InputKind::Video)
        return IsoContent::Picture;
    MediaItem::Type type = MediaItem::Type::Video;
    const bool known = MediaItem::typeOf(input.settings.value(QStringLiteral("file")).toString(), &type);
    return known && type == MediaItem::Type::Audio ? IsoContent::AudioOnly : IsoContent::Picture;
}

QSet<InputId> MultiCorderSettings::audioOnlyIds(const QList<Input> &inputs)
{
    QSet<InputId> ids;
    for (const Input &input : inputs) {
        if (contentOf(input) == IsoContent::AudioOnly)
            ids.insert(input.id);
    }
    return ids;
}

int MultiCorderSettings::pictureCount(const QList<InputId> &marked, const QList<Input> &inputs)
{
    return int(std::count_if(inputs.cbegin(), inputs.cend(), [&marked](const Input &input) {
        return marked.contains(input.id) && contentOf(input) == IsoContent::Picture;
    }));
}

void MultiCorderSettings::keepOnly(const QList<Input> &inputs)
{
    QSet<InputId> existing;
    for (const Input &input : inputs)
        existing.insert(input.id);
    isoInputs.removeIf([&existing](InputId id) { return !existing.contains(id); });
}

void MultiCorderSettings::writeTo(QVariantMap &map) const
{
    map.insert(IsoInputsKey, idsTo(isoInputs));
    map.insert(IsoQualityKey, isoQuality == IsoQuality::ProResProxy ? ProResProxyName : SameAsProgramName);
    map.insert(IsoWithRecordingKey, isoWithRecording);
    map.insert(ReplayEnabledKey, replayEnabled);
    map.insert(ReplaySecondsKey, replaySeconds);
}

MultiCorderSettings MultiCorderSettings::fromMap(const QVariantMap &map)
{
    MultiCorderSettings settings;
    settings.isoInputs = idsFrom(map.value(IsoInputsKey));
    if (map.value(IsoQualityKey).toString() == ProResProxyName)
        settings.isoQuality = IsoQuality::ProResProxy;
    settings.isoWithRecording = map.value(IsoWithRecordingKey, settings.isoWithRecording).toBool();
    settings.replayEnabled = map.value(ReplayEnabledKey, settings.replayEnabled).toBool();
    const int seconds = map.value(ReplaySecondsKey, settings.replaySeconds).toInt();
    settings.replaySeconds = std::clamp(seconds, ReplayMinSeconds, ReplayMaxSeconds);
    return settings;
}

} // namespace fourclip

#include "ApiAudioState.h"

#include "AudioModel.h"
#include "AudioSettingsController.h"

#include <QJsonArray>

namespace fourclip {

namespace ApiAudioState {

namespace {

QJsonArray channelList(const AudioModel &model)
{
    QJsonArray channels;
    const QList<AudioChannel> list = model.channels();
    for (int row = 0; row < list.size(); ++row) {
        const AudioChannel &channel = list.at(row);
        channels.append(QJsonObject{
            {QStringLiteral("number"), row + 1},
            {QStringLiteral("id"), channel.id},
            {QStringLiteral("device"), channel.device},
            {QStringLiteral("name"), channel.name},
            {QStringLiteral("master"), channel.master},
            {QStringLiteral("volume"), AudioVolume::percentFromDb(channel.volumeDb)},
            {QStringLiteral("volumeDb"), channel.volumeDb},
            {QStringLiteral("muted"), channel.muted},
            {QStringLiteral("buses"), QJsonArray::fromStringList(channel.master ? QStringList()
                                                                                 : AudioMixes::letters(channel.mixes))},
        });
    }
    return channels;
}

QJsonArray busList(const AudioSettings &settings)
{
    QJsonArray buses;
    for (int mix = AudioMixes::FirstBus; mix < AudioMixes::Count; ++mix) {
        const AudioBus &bus = settings.bus(mix);
        buses.append(QJsonObject{{QStringLiteral("bus"), AudioMixes::letter(mix)},
                                 {QStringLiteral("name"), bus.name},
                                 {QStringLiteral("active"), bus.active}});
    }
    return buses;
}

} // namespace

QJsonObject data(const ApiAudioTargets &targets)
{
    if (!targets.available())
        return {};
    return {{QStringLiteral("channels"), channelList(*targets.channels)},
            {QStringLiteral("buses"), busList(targets.settings->settings())}};
}

} // namespace ApiAudioState

} // namespace fourclip

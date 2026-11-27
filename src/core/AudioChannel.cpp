#include "AudioChannel.h"

#include <algorithm>

namespace fourclip::AudioChannels {

AudioChannelId nextId(const QList<AudioChannel> &channels)
{
    AudioChannelId next = 0;
    for (const AudioChannel &channel : channels)
        next = std::max(next, channel.id + 1);
    return next;
}

void assignMissingIds(QList<AudioChannel> &channels)
{
    AudioChannelId next = nextId(channels);
    QList<AudioChannelId> seen;
    for (AudioChannel &channel : channels) {
        // Id repetido (preset editado à mão) também ganha um novo: dois canais nunca dividem id.
        if (channel.id < 0 || seen.contains(channel.id))
            channel.id = next++;
        seen.append(channel.id);
    }
}

int sourceCount(const QList<AudioChannel> &channels)
{
    return int(std::count_if(channels.cbegin(), channels.cend(), [](const AudioChannel &c) { return !c.master; }));
}

} // namespace fourclip::AudioChannels

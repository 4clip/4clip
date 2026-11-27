#include "AudioChannelNames.h"

#include <algorithm>

namespace fourclip {

namespace {

constexpr int StereoInputs = 2;
constexpr int FirstNumber = 1; // "Microfone 1"
constexpr int SecondCopy = 2;  // "Mesa de som" já existe: "Mesa de som 2"

} // namespace

QString AudioChannelNames::suggested(const Device &device, const QList<AudioChannel> &channels)
{
    if (device.builtIn) {
#if defined(Q_OS_MACOS)
        const QString name = tr("Microfone do Mac");
#else
        const QString name = tr("Microfone do computador");
#endif
        return taken(name, channels) ? numbered(name + QStringLiteral(" %1"), channels, SecondCopy) : name;
    }
    if (device.inputs >= StereoInputs) {
        const QString name = tr("Mesa de som");
        return taken(name, channels) ? numbered(name + QStringLiteral(" %1"), channels, SecondCopy) : name;
    }
    return numbered(tr("Microfone %1"), channels, FirstNumber);
}

QString AudioChannelNames::cleaned(const QString &name)
{
    return name.trimmed().left(MaxLength).trimmed();
}

QString AudioChannelNames::duplicateOf(const QString &name, const QList<AudioChannel> &channels,
                                       AudioChannelId except)
{
    const QString wanted = cleaned(name);
    if (wanted.isEmpty())
        return {};
    const auto found = std::find_if(channels.cbegin(), channels.cend(), [&](const AudioChannel &channel) {
        return (except == NoAudioChannel || channel.id != except) && channel.name.compare(wanted, Qt::CaseInsensitive) == 0;
    });
    return found != channels.cend() ? found->name : QString();
}

bool AudioChannelNames::taken(const QString &name, const QList<AudioChannel> &channels)
{
    return !duplicateOf(name, channels, NoAudioChannel).isEmpty();
}

// O primeiro "pattern" com número a partir de `first` que nenhum canal usa.
QString AudioChannelNames::numbered(const QString &pattern, const QList<AudioChannel> &channels, int first)
{
    for (int number = first;; ++number) {
        const QString name = pattern.arg(number);
        if (!taken(name, channels))
            return name;
    }
}

} // namespace fourclip

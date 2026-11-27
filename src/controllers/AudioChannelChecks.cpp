#include "AudioChannelChecks.h"

#include "AudioDeviceNames.h"
#include "AudioInputWatch.h"
#include "AudioModel.h"
#include "AudioSettingsController.h"
#include "Engine.h"

#include <algorithm>

namespace fourclip {

namespace {

bool toMaster(AudioMixes::Mask mixes)
{
    return mixes & AudioMixes::bit(AudioMixes::Master);
}

} // namespace

AudioChannelChecks::AudioChannelChecks(Parts parts, QObject *parent)
    : QObject(parent)
    , m_engine(parts.engine)
    , m_channels(parts.channels)
    , m_inputs(parts.inputs)
    , m_settings(parts.settings)
{
    Q_ASSERT(parts.engine && parts.channels && parts.inputs && parts.settings);
}

QString AudioChannelChecks::usedBy(const QString &device, int exceptRow) const
{
    return channelWith(device, exceptRow, AudioMixes::Mask(0));
}

QString AudioChannelChecks::sameSource(const QString &device, int mixes, int exceptRow) const
{
    return toMaster(AudioMixes::Mask(mixes)) ? channelWith(device, exceptRow, AudioMixes::MasterOnly) : QString();
}

// `required`: mixagens que o outro canal também precisa ter (0: qualquer uma).
QString AudioChannelChecks::channelWith(const QString &device, int exceptRow, AudioMixes::Mask required) const
{
    if (device.isEmpty())
        return {};
    const QString wanted = m_inputs->resolve(device);
    for (int row = 0; row < m_channels->rowCount(); ++row) {
        const AudioChannel channel = m_channels->channel(row);
        if (row == exceptRow || channel.master || channel.device.isEmpty())
            continue;
        if (m_inputs->resolve(channel.device) == wanted && (channel.mixes & required) == required)
            return channel.name;
    }
    return {};
}

bool AudioChannelChecks::feedbackRisk(const QString &device) const
{
    const AudioInputDevice *input = m_inputs->find(device);
    return input && input->builtIn && monitorsOnBuiltInSpeakers();
}

bool AudioChannelChecks::monitorsOnBuiltInSpeakers() const
{
    const QString monitor = m_settings->settings().monitoringDevice();
    if (monitor.isEmpty())
        return false;
    const QList<DeviceInfo> outputs = m_engine->audioOutputDevices();
    const auto found = std::find_if(outputs.cbegin(), outputs.cend(), [&](const DeviceInfo &d) { return d.id == monitor; });
    return found != outputs.cend() && AudioDeviceNames::looksBuiltIn(found->name);
}

QStringList AudioChannelChecks::usedDevices() const
{
    QStringList devices;
    for (const AudioChannel &channel : m_channels->channels()) {
        if (!channel.master && !channel.device.isEmpty())
            devices.append(channel.device);
    }
    return devices;
}

} // namespace fourclip

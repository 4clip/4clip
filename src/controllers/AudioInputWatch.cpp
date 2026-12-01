#include "AudioInputWatch.h"

#include "AudioModel.h"
#include "Engine.h"
#include "Logging.h"
#include "MicrophoneAccess.h"

#include <QMediaDevices>

#include <algorithm>

namespace fourclip {

AudioInputWatch::AudioInputWatch(Engine *engine, AudioModel *channels, MicrophoneAccess *access, QObject *parent)
    : QObject(parent)
    , m_engine(engine)
    , m_channels(channels)
    , m_access(access)
{
    Q_ASSERT(engine && channels);
    connect(channels, &QAbstractItemModel::modelReset, this, &AudioInputWatch::restart);
    connect(channels, &QAbstractItemModel::rowsInserted, this, &AudioInputWatch::check);
    if (access)
        connect(access, &MicrophoneAccess::changed, this, &AudioInputWatch::check);
    // O Qt escuta o aviso do sistema (no Windows, IMMNotificationClient). Listar de 3 em 3 segundos
    // abria o WASAPI na thread da interface.
    auto *system = new QMediaDevices(this);
    connect(system, &QMediaDevices::audioInputsChanged, this, &AudioInputWatch::check);
}

void AudioInputWatch::restart()
{
    // Preset novo: o que não estiver no computador agora é "não encontrado", não "desconectado".
    m_seen.clear();
    m_unavailable.clear();
    check();
}

void AudioInputWatch::check()
{
    if (!m_engine || !m_channels)
        return;
    const QList<AudioInputDevice> devices = m_engine->audioInputDevices();
    const bool changed = devices != m_devices;
    m_devices = devices;
    for (const AudioInputDevice &device : devices)
        m_seen.insert(device.id);
    for (int row = 0; row < m_channels->rowCount(); ++row)
        updateChannel(row);
    if (changed)
        emit devicesChanged();
}

const AudioInputDevice *AudioInputWatch::find(const QString &device) const
{
    const bool isDefault = device == DefaultAudioDevice;
    const auto found = std::find_if(m_devices.cbegin(), m_devices.cend(), [&](const AudioInputDevice &each) {
        return isDefault ? each.isDefault : each.id == device;
    });
    return found != m_devices.cend() ? &*found : nullptr;
}

QString AudioInputWatch::resolve(const QString &device) const
{
    const AudioInputDevice *found = find(device);
    return found ? found->id : device;
}

void AudioInputWatch::updateChannel(int row)
{
    const AudioChannel channel = m_channels->channel(row);
    if (channel.master || channel.device.isEmpty())
        return;
    const auto state = AudioModel::SourceState(stateOf(channel));
    const bool unavailable = state == AudioModel::SourceDisconnected || state == AudioModel::SourceNotFound;
    const bool wasUnavailable = m_unavailable.contains(channel.id);
    if (unavailable)
        m_unavailable.insert(channel.id);
    else
        m_unavailable.remove(channel.id);

    const AudioInputDevice *device = find(channel.device);
    AudioModel::Source source{QString(), 2, false, state};
    if (device)
        source = {device->name, device->inputs, device->builtIn, state};
    m_channels->setSource(channel.id, source);
    if (!wasUnavailable && state == AudioModel::SourceDisconnected)
        warnDisconnected(channel);
    // O aparelho voltou: a fonte é refeita no mesmo aparelho (nunca troca sozinho de aparelho).
    if (wasUnavailable && !unavailable && m_engine) {
        qCInfo(lcApp) << "Aparelho de entrada voltou:" << channel.device;
        m_engine->updateAudioChannel(channel);
    }
}

int AudioInputWatch::stateOf(const AudioChannel &channel) const
{
    if (m_access && m_access->status() == MicrophoneAccess::Status::Denied)
        return AudioModel::SourceNoPermission;
    if (channel.device == DefaultAudioDevice || find(channel.device))
        return AudioModel::SourceReady;
    return m_seen.contains(channel.device) ? AudioModel::SourceDisconnected : AudioModel::SourceNotFound;
}

void AudioInputWatch::warnDisconnected(const AudioChannel &channel)
{
    qCInfo(lcApp) << "Aparelho de entrada sumiu:" << channel.device;
    emit noticeRaised(tr("%1: o aparelho foi desconectado. O canal volta sozinho quando ele for ligado de novo.")
                          .arg(channel.name));
}

} // namespace fourclip

#include "AudioInputProbe.h"

#include "AudioChannel.h"
#include "AudioInputListModel.h"
#include "AudioInputWatch.h"
#include "Engine.h"
#include "Logging.h"
#include "MicrophoneAccess.h"

namespace fourclip {

AudioInputProbe::AudioInputProbe(Engine *engine, AudioInputWatch *inputs, MicrophoneAccess *access, QObject *parent)
    : QObject(parent)
    , m_engine(engine)
    , m_inputs(inputs)
    , m_access(access)
    , m_devices(new AudioInputListModel(this))
{
    Q_ASSERT(engine && inputs);
    m_clock.start();
    m_listenTimer.setSingleShot(true);
    m_listenTimer.setInterval(ListenMs);
    connect(&m_listenTimer, &QTimer::timeout, this, &AudioInputProbe::finishListening);
    connect(engine, &Engine::deviceProbeLevels, this, [this](const QList<AudioDeviceLevel> &levels) {
        if (m_open)
            m_devices->setLevels(levels, m_clock.elapsed());
    });
    if (access)
        connect(access, &MicrophoneAccess::changed, this, &AudioInputProbe::permissionChanged);
}

AudioInputProbe::~AudioInputProbe()
{
    close();
}

int AudioInputProbe::deviceCount() const
{
    return int(m_inputs->devices().size());
}

int AudioInputProbe::permission() const
{
    return int(m_access ? m_access->status() : MicrophoneAccess::Status::Granted);
}

void AudioInputProbe::open(const QString &channelDevice, const QString &channelDeviceName)
{
    m_open = true;
    m_channelDevice = channelDevice;
    m_missing = {channelDevice, channelDeviceName.isEmpty() ? channelDevice : channelDeviceName};
    start();
}

void AudioInputProbe::close()
{
    if (!m_open)
        return;
    m_open = false;
    m_listenTimer.stop();
    setListening(false);
    if (m_engine)
        m_engine->stopDeviceProbe();
}

void AudioInputProbe::listenAgain()
{
    if (m_open)
        start();
}

void AudioInputProbe::start()
{
    m_inputs->check();
    const bool present = m_channelDevice.isEmpty() || m_channelDevice == DefaultAudioDevice
                         || m_inputs->find(m_channelDevice);
    m_devices->setDevices(m_inputs->devices(), present ? AudioInputDevice() : m_missing, m_clock.elapsed());
    emit devicesChanged();
    m_engine->startDeviceProbe(probedDevices());
    setListening(true);
    m_listenTimer.start();
    qCDebug(lcApp) << "Escuta de aparelhos ligada:" << probedDevices();
}

// O aparelho do canal primeiro (o operador quer vê-lo acender), depois os outros, até o limite.
QStringList AudioInputProbe::probedDevices() const
{
    QStringList devices;
    const QString current = m_inputs->resolve(m_channelDevice);
    if (m_inputs->find(m_channelDevice))
        devices.append(current);
    for (const AudioInputDevice &device : m_inputs->devices()) {
        if (devices.size() < Engine::MaxProbedDevices && !devices.contains(device.id))
            devices.append(device.id);
    }
    return devices;
}

void AudioInputProbe::finishListening()
{
    m_devices->sortBySound();
    setListening(false);
    emit listened();
}

void AudioInputProbe::setListening(bool listening)
{
    if (m_listening == listening)
        return;
    m_listening = listening;
    emit listeningChanged();
}

QString AudioInputProbe::initialDevice(const QStringList &usedDevices) const
{
    QStringList used;
    for (const QString &device : usedDevices)
        used.append(m_inputs->resolve(device)); // "default" conta como o aparelho padrão de agora
    const QList<AudioInputListModel::Row> &rows = m_devices->rows();
    for (const AudioInputListModel::Row &row : rows) {
        if (row.kind == AudioInputListModel::KindDevice && m_devices->hasSound(row))
            return row.device.id;
    }
    for (const AudioInputListModel::Row &row : rows) {
        if (row.kind == AudioInputListModel::KindDevice && !used.contains(row.device.id))
            return row.device.id;
    }
    return m_inputs->devices().isEmpty() ? QString() : DefaultAudioDevice;
}

int AudioInputProbe::inputsOf(const QString &device) const
{
    const AudioInputDevice *found = m_inputs->find(device);
    return found ? found->inputs : 2;
}

void AudioInputProbe::requestPermission()
{
    if (m_access)
        m_access->request();
}

void AudioInputProbe::openPermissionSettings()
{
    if (m_access)
        m_access->openSystemSettings();
}

} // namespace fourclip

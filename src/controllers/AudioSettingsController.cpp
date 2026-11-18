#include "AudioSettingsController.h"

#include "Engine.h"
#include "Logging.h"

#include <algorithm>

namespace take {

AudioSettingsController::AudioSettingsController(Engine *engine, QObject *parent)
    : QObject(parent)
    , m_engine(engine)
{
    Q_ASSERT(engine);
    // Não há aviso do sistema quando uma interface USB entra ou sai: confere de tempos em tempos.
    m_deviceWatch.setInterval(DeviceCheckIntervalMs);
    connect(&m_deviceWatch, &QTimer::timeout, this, &AudioSettingsController::checkMonitorDevice);
}

void AudioSettingsController::reset(const AudioSettings &settings)
{
    const AudioSettings clamped = settings.clamped();
    if (clamped == m_settings)
        return;
    m_settings = clamped;
    m_monitorAvailable = monitorAvailable();
    updateDeviceWatch();
    emit changed();
    emit devicesChanged(); // o dispositivo guardado pode não existir aqui
    if (!m_monitorAvailable)
        reportMissingMonitor();
}

void AudioSettingsController::refreshDevices()
{
    if (!checkMonitorDevice())
        emit devicesChanged();
}

QVariantList AudioSettingsController::outputDevices() const
{
    QVariantList list;
    if (!m_engine)
        return list;
    for (const DeviceInfo &device : m_engine->audioOutputDevices())
        list.append(QVariantMap{{QStringLiteral("id"), device.id}, {QStringLiteral("name"), device.name}});
    if (!m_settings.monitorDevice.isEmpty() && !knownDevice(m_settings.monitorDevice)) {
        list.append(QVariantMap{{QStringLiteral("id"), m_settings.monitorDevice},
                                {QStringLiteral("name"), m_settings.monitorDevice},
                                {QStringLiteral("missing"), true}});
    }
    return list;
}

void AudioSettingsController::update(const QVariantMap &fields)
{
    QVariantMap merged = m_settings.toMap();
    for (auto it = fields.cbegin(); it != fields.cend(); ++it)
        merged.insert(it.key(), it.value());
    AudioSettings next = AudioSettings::fromMap(merged);
    if (next.monitorDevice != m_settings.monitorDevice && !next.monitorDevice.isEmpty()
        && !knownDevice(next.monitorDevice)) {
        qCWarning(lcApp) << "Saída de áudio desconhecida ignorada:" << next.monitorDevice;
        next.monitorDevice = m_settings.monitorDevice;
    }
    // Escolher de novo a mesma saída recria o monitoramento (ela pode ter caído e voltado).
    const auto chosen = fields.constFind(QStringLiteral("monitorDevice"));
    const bool chosenAgain = chosen != fields.cend() && chosen->toString() == m_settings.monitorDevice;
    apply(next);
    if (chosenAgain)
        reapplyMonitor();
}

void AudioSettingsController::reapplyMonitor()
{
    if (m_settings.monitorDevice.isEmpty() || checkMonitorDevice())
        return; // nada a monitorar, ou a mudança de estado já recriou
    if (m_monitorAvailable && m_engine)
        m_engine->reapplyAudioMonitoring();
}

void AudioSettingsController::restoreDefaults()
{
    apply(AudioSettings{});
}

bool AudioSettingsController::monitorAvailable() const
{
    return m_settings.monitorDevice.isEmpty() || knownDevice(m_settings.monitorDevice);
}

bool AudioSettingsController::knownDevice(const QString &id) const
{
    if (!m_engine)
        return false;
    const QList<DeviceInfo> devices = m_engine->audioOutputDevices();
    return std::any_of(devices.cbegin(), devices.cend(), [&](const DeviceInfo &device) { return device.id == id; });
}

void AudioSettingsController::apply(const AudioSettings &settings)
{
    if (settings == m_settings)
        return;
    const bool deviceChanged = settings.monitorDevice != m_settings.monitorDevice;
    m_settings = settings;
    if (m_engine)
        m_engine->setAudioSettings(m_settings);
    qCDebug(lcApp) << "Configurações de áudio:" << m_settings.toMap();
    emit changed();
    if (deviceChanged) {
        m_monitorAvailable = monitorAvailable();
        updateDeviceWatch();
        emit devicesChanged();
    }
}

bool AudioSettingsController::checkMonitorDevice()
{
    const bool available = monitorAvailable();
    if (available == m_monitorAvailable)
        return false;
    m_monitorAvailable = available;
    qCInfo(lcApp) << "Saída de monitoramento" << (available ? "voltou:" : "sumiu:") << m_settings.monitorDevice;
    if (m_engine)
        m_engine->reapplyAudioMonitoring();
    emit devicesChanged();
    if (!available)
        reportMissingMonitor();
    return true;
}

void AudioSettingsController::reportMissingMonitor()
{
    emit errorOccurred(tr("A saída de monitoramento não foi encontrada: a técnica está sem retorno. "
                          "Reconecte o dispositivo ou escolha outro em Configurações › Áudio."));
}

void AudioSettingsController::updateDeviceWatch()
{
    if (m_settings.monitorDevice.isEmpty())
        m_deviceWatch.stop();
    else if (!m_deviceWatch.isActive())
        m_deviceWatch.start();
}

} // namespace take

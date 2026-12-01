#include "AudioOutputGuard.h"

#include "Engine.h"
#include "Logging.h"

#include <QMediaDevices>

namespace fourclip {

namespace {

QStringList devicesOf(const QList<AudioOutputRoute> &routes)
{
    QStringList devices;
    for (const AudioOutputRoute &route : routes)
        devices.append(route.device);
    devices.removeDuplicates();
    return devices;
}

} // namespace

AudioOutputGuard::AudioOutputGuard(Engine *engine, QObject *parent)
    : QObject(parent)
    , m_engine(engine)
{
    m_timer.setInterval(CheckIntervalMs);
    connect(&m_timer, &QTimer::timeout, this, &AudioOutputGuard::check);
    auto *system = new QMediaDevices(this);
    connect(system, &QMediaDevices::audioOutputsChanged, this, [this] {
        m_presentKnown = false;
        check();
    });
}

void AudioOutputGuard::follow(const AudioSettings &settings)
{
    m_presentKnown = false;
    const QStringList usedBefore = m_settings.usedDevices();
    m_settings = settings;
    const QList<AudioDeviceWatch::Change> changes = m_watch.update(m_settings.usedDevices(), presentDevices());
    updateTimer();
    if (m_settings.usedDevices() != usedBefore)
        emit devicesChanged();
    for (const AudioDeviceWatch::Change &change : changes) {
        if (!change.available)
            reportMissing(change.device);
    }
    recoverSilentOutputs();
}

bool AudioOutputGuard::check()
{
    const QList<AudioDeviceWatch::Change> changes = m_watch.update(m_settings.usedDevices(), presentDevices());
    if (!changes.isEmpty()) {
        QStringList devices;
        for (const AudioDeviceWatch::Change &change : changes) {
            qCInfo(lcApp) << "Saída de áudio" << (change.available ? "voltou:" : "sumiu:") << change.device;
            devices.append(change.device);
        }
        reapply(devices);
        emit devicesChanged();
        for (const AudioDeviceWatch::Change &change : changes) {
            if (!change.available)
                reportMissing(change.device);
        }
    }
    recoverSilentOutputs();
    return !changes.isEmpty();
}

void AudioOutputGuard::retry(const QString &device)
{
    // Escolher de novo é pedir outra tentativa: calada de novo, avisa de novo.
    m_reportedSilent.removeIf([&](const AudioOutputRoute &route) { return route.device == device; });
    m_reapplied.clear();
    check();
    // Tocando, mas pode ter morrido sem aviso (o monitoramento da libobs não diz).
    if (!m_watch.isMissing(device) && !m_reapplied.contains(device))
        reapply({device});
}

QStringList AudioOutputGuard::presentDevices() const
{
    if (m_presentKnown)
        return m_presentIds;
    m_presentIds.clear();
    if (m_engine) {
        for (const DeviceInfo &device : m_engine->audioOutputDevices())
            m_presentIds.append(device.id);
    }
    m_presentKnown = true;
    return m_presentIds;
}

void AudioOutputGuard::reapply(const QStringList &devices)
{
    if (!m_engine || devices.isEmpty())
        return;
    m_engine->reapplyAudioDevices(devices);
    m_reapplied.append(devices);
}

// Saída calada com o dispositivo presente: recria uma vez; se continuar calada, avisa e espera
// o operador (escolher de novo ou reconectar). Recriar a cada conferência cortaria o
// monitoramento quando ele divide o dispositivo.
void AudioOutputGuard::recoverSilentOutputs()
{
    QList<AudioOutputRoute> silent = silentPresentOutputs();
    QList<AudioOutputRoute> fresh;
    for (const AudioOutputRoute &route : std::as_const(silent)) {
        if (!m_reportedSilent.contains(route))
            fresh.append(route);
    }
    if (!fresh.isEmpty()) {
        reapply(devicesOf(fresh));
        silent = silentPresentOutputs();
    }
    for (const AudioOutputRoute &route : std::as_const(silent)) {
        if (!m_reportedSilent.contains(route))
            reportSilent(route);
    }
    m_reportedSilent = silent; // a que voltou a tocar sai da conta
}

// As do motor que as configurações pedem e cujo dispositivo existe (a que sumiu já foi avisada).
QList<AudioOutputRoute> AudioOutputGuard::silentPresentOutputs() const
{
    QList<AudioOutputRoute> result;
    if (!m_engine)
        return result;
    const QList<AudioOutputRoute> wanted = m_settings.outputRoutes();
    for (const AudioOutputRoute &route : m_engine->silentAudioOutputs()) {
        if (wanted.contains(route) && !m_watch.isMissing(route.device))
            result.append(route);
    }
    return result;
}

void AudioOutputGuard::reportMissing(const QString &device)
{
    if (device == m_settings.monitorDevice)
        emit errorOccurred(tr("A saída de monitoramento não foi encontrada: a técnica está sem retorno. "
                              "Reconecte o dispositivo ou escolha outro em Configurações › Áudio."));
    for (int mix = AudioMixes::FirstBus; mix < AudioMixes::Count; ++mix) {
        const AudioBus &bus = m_settings.bus(mix);
        if (bus.active && bus.outputDevice == device)
            emit errorOccurred(tr("A saída física do bus %1 não foi encontrada: ele está sem som. "
                                  "Reconecte o dispositivo ou escolha outro em Configurações › Áudio.")
                                   .arg(AudioMixes::letter(mix)));
    }
    if (device == m_settings.headphonesDevice)
        emit errorOccurred(tr("A saída dos fones não foi encontrada. "
                              "Reconecte o dispositivo ou escolha outro em Configurações › Áudio."));
}

void AudioOutputGuard::reportSilent(const AudioOutputRoute &route)
{
    qCWarning(lcApp) << "Saída de áudio calada:" << AudioMixes::letter(route.mix) << route.device;
    if (AudioMixes::isBus(route.mix) && m_settings.bus(route.mix).outputDevice == route.device)
        emit errorOccurred(tr("A saída física do bus %1 parou ou não abriu: ele está sem som. "
                              "Reconecte o dispositivo ou escolha a saída de novo em Configurações › Áudio.")
                               .arg(AudioMixes::letter(route.mix)));
    if (route.mix == m_settings.headphonesMix && route.device == m_settings.headphonesDevice)
        emit errorOccurred(tr("A saída dos fones parou ou não abriu: os fones estão sem som. "
                              "Reconecte o dispositivo ou escolha a saída de novo em Configurações › Áudio."));
}

void AudioOutputGuard::updateTimer()
{
    if (m_settings.usedDevices().isEmpty())
        m_timer.stop();
    else if (!m_timer.isActive())
        m_timer.start();
}

} // namespace fourclip

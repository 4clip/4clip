#include "AudioSettingsController.h"

#include "Engine.h"
#include "Logging.h"

#include <utility>

namespace fourclip {

namespace {

const QString MonitorDeviceKey = QStringLiteral("monitorDevice");
const QString HeadphonesDeviceKey = QStringLiteral("headphonesDevice");
const QString OutputDeviceKey = QStringLiteral("outputDevice");

QVariantMap busMap(int mix, const AudioBus &bus)
{
    return {{QStringLiteral("letter"), AudioMixes::letter(mix)},
            {QStringLiteral("mix"), mix},
            {QStringLiteral("name"), bus.name},
            {QStringLiteral("active"), bus.active},
            {OutputDeviceKey, bus.outputDevice}};
}

} // namespace

AudioSettingsController::AudioSettingsController(Engine *engine, QObject *parent)
    : QObject(parent)
    , m_engine(engine)
    , m_guard(engine)
{
    Q_ASSERT(engine);
    connect(&m_guard, &AudioOutputGuard::devicesChanged, this, &AudioSettingsController::devicesChanged);
    connect(&m_guard, &AudioOutputGuard::errorOccurred, this, &AudioSettingsController::errorOccurred);
}

void AudioSettingsController::reset(const AudioSettings &settings)
{
    AudioSettings clamped = settings.clamped();
    keepLockedBusesActive(clamped);
    if (clamped == m_settings)
        return;
    const bool busesDiffer = clamped.buses != m_settings.buses;
    m_settings = clamped;
    sendOutputs();
    emit changed();
    if (busesDiffer)
        emit busesChanged();
    emit devicesChanged(); // um dispositivo guardado pode não existir aqui
    m_guard.follow(m_settings);
}

void AudioSettingsController::refreshDevices()
{
    m_guard.invalidatePresent();
    if (!m_guard.check())
        emit devicesChanged();
}

QVariantList AudioSettingsController::buses() const
{
    QVariantList list;
    for (int mix = AudioMixes::FirstBus; mix < AudioMixes::Count; ++mix)
        list.append(busMap(mix, m_settings.bus(mix)));
    return list;
}

QVariantList AudioSettingsController::activeBuses() const
{
    QVariantList list;
    for (int mix = AudioMixes::FirstBus; mix < AudioMixes::Count; ++mix) {
        if (m_settings.bus(mix).active)
            list.append(busMap(mix, m_settings.bus(mix)));
    }
    return list;
}

QVariantList AudioSettingsController::outputDevices() const
{
    QVariantList list;
    if (!m_engine)
        return list;
    for (const DeviceInfo &device : m_engine->audioOutputDevices())
        list.append(QVariantMap{{QStringLiteral("id"), device.id}, {QStringLiteral("name"), device.name}});
    // Os escolhidos que este computador não tem (agora): guardados no preset, marcados.
    QStringList stored{m_settings.monitorDevice, m_settings.headphonesDevice};
    for (const AudioBus &bus : m_settings.buses)
        stored.append(bus.outputDevice);
    stored.removeDuplicates();
    for (const QString &id : std::as_const(stored)) {
        if (!id.isEmpty() && !knownDevice(id))
            list.append(QVariantMap{{QStringLiteral("id"), id}, {QStringLiteral("name"), id}, {QStringLiteral("missing"), true}});
    }
    return list;
}

void AudioSettingsController::update(const QVariantMap &fields)
{
    QVariantMap merged = m_settings.toMap();
    for (auto it = fields.cbegin(); it != fields.cend(); ++it) {
        if (it.key() != QLatin1String("buses")) // buses mudam por updateBus
            merged.insert(it.key(), it.value());
    }
    AudioSettings next = AudioSettings::fromMap(merged);
    next.monitorDevice = keptDevice(next.monitorDevice, m_settings.monitorDevice);
    next.headphonesDevice = keptDevice(next.headphonesDevice, m_settings.headphonesDevice);
    const AudioSettings previous = m_settings;
    apply(next);
    // Escolher de novo a mesma saída recria as saídas (ela pode ter caído e voltado).
    reapplyIfChosenAgain(fields, MonitorDeviceKey, previous.monitorDevice);
    reapplyIfChosenAgain(fields, HeadphonesDeviceKey, previous.headphonesDevice);
}

void AudioSettingsController::updateBus(const QString &letter, const QVariantMap &fields)
{
    const int mix = AudioMixes::fromLetter(letter);
    if (!AudioMixes::isBus(mix))
        return;
    AudioSettings next = m_settings;
    AudioBus &bus = next.bus(mix);
    const QString previousOutput = bus.outputDevice;
    if (fields.contains(QStringLiteral("name")))
        bus.name = fields.value(QStringLiteral("name")).toString().trimmed();
    if (fields.contains(QStringLiteral("active")))
        bus.active = fields.value(QStringLiteral("active")).toBool();
    if (fields.contains(OutputDeviceKey))
        bus.outputDevice = keptDevice(fields.value(OutputDeviceKey).toString(), bus.outputDevice);
    if (!apply(next).isEmpty())
        return;
    reapplyIfChosenAgain(fields, OutputDeviceKey, previousOutput);
}

QString AudioSettingsController::setBusActive(int mix, bool active)
{
    if (!AudioMixes::isBus(mix))
        return {};
    AudioSettings next = m_settings;
    next.bus(mix).active = active;
    return apply(next);
}

void AudioSettingsController::reapplyIfChosenAgain(const QVariantMap &fields, const QString &key, const QString &current)
{
    const auto chosen = fields.constFind(key);
    if (chosen != fields.cend() && !current.isEmpty() && chosen->toString() == current)
        m_guard.retry(current);
}

void AudioSettingsController::restoreDefaults()
{
    apply(AudioSettings{});
}

bool AudioSettingsController::knownDevice(const QString &id) const
{
    return m_guard.presentDevices().contains(id);
}

// O operador só escolhe saídas que o computador tem; um id desconhecido mantém a atual.
QString AudioSettingsController::keptDevice(const QString &chosen, const QString &current) const
{
    if (chosen == current || chosen.isEmpty() || knownDevice(chosen))
        return chosen;
    qCWarning(lcApp) << "Saída de áudio desconhecida ignorada:" << chosen;
    return current;
}

QString AudioSettingsController::apply(const AudioSettings &settings)
{
    const AudioSettings next = settings.clamped();
    if (next == m_settings)
        return {};
    const QString refusal = lockedBus(next);
    if (!refusal.isEmpty()) {
        qCInfo(lcApp) << "Bus no ar não foi desligado:" << refusal;
        emit errorOccurred(refusal); // nada mudou: o switch da tela volta sozinho (Qt.binding)
        return refusal;
    }
    const bool busesDiffer = next.buses != m_settings.buses;
    const bool engineDiffers = !next.sameForEngine(m_settings);
    m_settings = next;
    if (m_engine && engineDiffers)
        m_engine->setAudioSettings(m_settings);
    sendOutputs();
    qCDebug(lcApp) << "Configurações de áudio:" << m_settings.toMap();
    emit changed();
    if (busesDiffer)
        emit busesChanged();
    m_guard.follow(m_settings);
    return {};
}

// O primeiro bus que `next` desliga e que está travado (leva o som de uma saída no ar).
QString AudioSettingsController::lockedBus(const AudioSettings &next) const
{
    if (!m_busLock)
        return {};
    for (int mix = AudioMixes::FirstBus; mix < AudioMixes::Count; ++mix) {
        if (!m_settings.bus(mix).active || next.bus(mix).active)
            continue;
        const QString refusal = m_busLock(mix);
        if (!refusal.isEmpty())
            return refusal;
    }
    return {};
}

void AudioSettingsController::keepLockedBusesActive(AudioSettings &next)
{
    if (!m_busLock)
        return;
    for (int mix = AudioMixes::FirstBus; mix < AudioMixes::Count; ++mix) {
        if (!m_settings.bus(mix).active || next.bus(mix).active || m_busLock(mix).isEmpty())
            continue;
        next.bus(mix).active = true;
        qCInfo(lcApp) << "Bus no ar continua ligado ao abrir o projeto:" << AudioMixes::letter(mix);
        emit errorOccurred(
            tr("O bus %1 continua ligado: ele leva o som de uma saída no ar.").arg(AudioMixes::letter(mix)));
    }
}

void AudioSettingsController::setExtraRoutes(const QList<AudioOutputRoute> &routes)
{
    if (routes == m_extraRoutes)
        return;
    m_extraRoutes = routes;
    sendOutputs();
}

void AudioSettingsController::sendOutputs()
{
    QList<AudioOutputRoute> routes = m_settings.outputRoutes();
    for (const AudioOutputRoute &route : std::as_const(m_extraRoutes)) {
        if (!routes.contains(route))
            routes.append(route);
    }
    if (routes == m_sentRoutes)
        return;
    m_sentRoutes = routes;
    if (m_engine)
        m_engine->setAudioOutputs(routes);
}

} // namespace fourclip

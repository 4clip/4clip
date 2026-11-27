#include "AudioSettings.h"

#include <QtGlobal>

#include <cmath>

namespace fourclip {

namespace {

const QString BusesKey = QStringLiteral("buses");
const QString NameKey = QStringLiteral("name");
const QString ActiveKey = QStringLiteral("active");
const QString OutputDeviceKey = QStringLiteral("outputDevice");
const QString NewInputsFollowVideoKey = QStringLiteral("newInputsFollowVideo");
const QString MuteNewCamerasKey = QStringLiteral("muteNewCameras");
const QString LimiterKey = QStringLiteral("limiter");
const QString LimiterCeilingKey = QStringLiteral("limiterCeilingDb");

// Na faixa e no passo do slider (-1,3 vira -1,5; meio passo arredonda para longe do zero).
double snappedCeiling(double db)
{
    if (!std::isfinite(db))
        return AudioSettings::DefaultLimiterCeilingDb;
    const double bounded = qBound(AudioSettings::MinLimiterCeilingDb, db, AudioSettings::MaxLimiterCeilingDb);
    return std::round(bounded / AudioSettings::LimiterCeilingStepDb) * AudioSettings::LimiterCeilingStepDb;
}

QVariantList busesToList(const std::array<AudioBus, AudioMixes::BusCount> &buses)
{
    QVariantList list;
    for (const AudioBus &bus : buses)
        list.append(QVariantMap{{NameKey, bus.name}, {ActiveKey, bus.active}, {OutputDeviceKey, bus.outputDevice}});
    return list;
}

std::array<AudioBus, AudioMixes::BusCount> busesFromList(const QVariantList &list)
{
    std::array<AudioBus, AudioMixes::BusCount> buses;
    for (qsizetype index = 0; index < list.size() && index < qsizetype(buses.size()); ++index) {
        const QVariantMap map = list.at(index).toMap();
        AudioBus &bus = buses[std::size_t(index)];
        bus.name = map.value(NameKey).toString().trimmed();
        bus.active = map.value(ActiveKey).toBool();
        bus.outputDevice = map.value(OutputDeviceKey).toString();
    }
    return buses;
}

} // namespace

AudioSettings AudioSettings::clamped() const
{
    AudioSettings result = *this;
    result.syncOffsetMs = qBound(MinSyncOffsetMs, syncOffsetMs, MaxSyncOffsetMs);
    result.referenceDb = qBound(MinReferenceDb, referenceDb, MaxReferenceDb);
    result.limiterCeilingDb = snappedCeiling(limiterCeilingDb);
    result.headphonesMix = result.effectiveMix(headphonesMix);
    return result;
}

bool AudioSettings::mixAvailable(int mix) const
{
    if (mix == AudioMixes::Master)
        return true;
    return AudioMixes::isBus(mix) && bus(mix).active;
}

int AudioSettings::effectiveMix(int mix) const
{
    return mixAvailable(mix) ? mix : AudioMixes::Master;
}

bool AudioSettings::monitorSharesHeadphones() const
{
    return !monitorDevice.isEmpty() && monitorDevice == headphonesDevice;
}

QString AudioSettings::monitoringDevice() const
{
    return monitorSharesHeadphones() ? QString() : monitorDevice;
}

AudioMixes::Mask AudioSettings::availableMixes() const
{
    AudioMixes::Mask mask = 0;
    for (int mix = AudioMixes::Master; mix < AudioMixes::Count; ++mix) {
        if (mixAvailable(mix))
            mask |= AudioMixes::bit(mix);
    }
    return mask;
}

QList<AudioOutputRoute> AudioSettings::outputRoutes() const
{
    QList<AudioOutputRoute> routes;
    for (int mix = AudioMixes::FirstBus; mix < AudioMixes::Count; ++mix) {
        if (bus(mix).active && !bus(mix).outputDevice.isEmpty())
            routes.append({mix, bus(mix).outputDevice});
    }
    // Fones no mesmo dispositivo e na mesma mixagem de um bus: já toca, não dobra o volume.
    const AudioOutputRoute headphones{headphonesMix, headphonesDevice};
    if (!headphonesDevice.isEmpty() && mixAvailable(headphonesMix) && !routes.contains(headphones))
        routes.append(headphones);
    return routes;
}

std::optional<AudioOutputRoute> AudioSettings::soloRoute() const
{
    if (headphonesDevice.isEmpty() || !mixAvailable(headphonesMix))
        return std::nullopt;
    return AudioOutputRoute{headphonesMix, headphonesDevice};
}

QStringList AudioSettings::usedDevices() const
{
    QStringList devices;
    if (!monitorDevice.isEmpty())
        devices.append(monitorDevice);
    for (const AudioOutputRoute &route : outputRoutes())
        devices.append(route.device);
    devices.removeDuplicates();
    return devices;
}

bool AudioSettings::sameForEngine(const AudioSettings &other) const
{
    AudioSettings withOtherDefaults = *this;
    withOtherDefaults.newInputs = other.newInputs;
    return withOtherDefaults == other;
}

QVariantMap AudioSettings::toMap() const
{
    return {
        {QStringLiteral("monitorDevice"), monitorDevice},
        {QStringLiteral("syncOffsetMs"), syncOffsetMs},
        {QStringLiteral("mono"), mono},
        {QStringLiteral("referenceDb"), referenceDb},
        {LimiterKey, limiter},
        {LimiterCeilingKey, limiterCeilingDb},
        {BusesKey, busesToList(buses)},
        {QStringLiteral("headphonesDevice"), headphonesDevice},
        {QStringLiteral("headphonesMix"), headphonesMix},
        {NewInputsFollowVideoKey, newInputs.followVideo},
        {MuteNewCamerasKey, newInputs.muteCameras},
    };
}

AudioSettings AudioSettings::fromMap(const QVariantMap &map)
{
    AudioSettings settings;
    settings.monitorDevice = map.value(QStringLiteral("monitorDevice")).toString();
    settings.syncOffsetMs = map.value(QStringLiteral("syncOffsetMs"), settings.syncOffsetMs).toInt();
    settings.mono = map.value(QStringLiteral("mono"), settings.mono).toBool();
    settings.referenceDb = map.value(QStringLiteral("referenceDb"), settings.referenceDb).toInt();
    settings.limiter = map.value(LimiterKey, settings.limiter).toBool();
    settings.limiterCeilingDb = map.value(LimiterCeilingKey, settings.limiterCeilingDb).toDouble();
    settings.buses = busesFromList(map.value(BusesKey).toList());
    settings.headphonesDevice = map.value(QStringLiteral("headphonesDevice")).toString();
    settings.headphonesMix = map.value(QStringLiteral("headphonesMix"), settings.headphonesMix).toInt();
    settings.newInputs.followVideo = map.value(NewInputsFollowVideoKey, settings.newInputs.followVideo).toBool();
    // Preset salvo antes desta opção: as câmeras novas continuavam com som (o padrão de preset novo é mudo).
    settings.newInputs.muteCameras = map.value(MuteNewCamerasKey, false).toBool();
    return settings.clamped();
}

} // namespace fourclip

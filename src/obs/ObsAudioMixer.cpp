#include "ObsAudioMixer.h"

#include "Logging.h"
#include "ObsPlatformNames.h"

#include <QStringList>

#include <algorithm>
#include <cmath>
#include <utility>

namespace fourclip {

namespace {

// Canais de saída da libobs a partir dos quais ficam as fontes de áudio
// (0–5 são usados pelo program, overlays e FTB).
constexpr uint32_t FirstAudioOutputChannel = 10;
constexpr uint32_t AudioOutputChannelEnd = FirstAudioOutputChannel + MaxAudioChannels;
constexpr float SilenceDb = -60.0f;
constexpr int64_t NanosecondsPerMs = 1000000;

float clampDb(float db)
{
    return std::isfinite(db) ? std::max(db, SilenceDb) : SilenceDb;
}

} // namespace

ObsAudioMixer::ObsAudioMixer(LevelsCallback onLevels)
    : m_onLevels(std::move(onLevels))
{
}

ObsAudioMixer::~ObsAudioMixer()
{
    clear();
}

QStringList ObsAudioMixer::load(const QList<AudioChannel> &channels, const AudioSettings &settings)
{
    clear();
    m_settings = settings;
    applyMonitorDevice();
    QStringList missing;
    for (const AudioChannel &channel : channels) {
        if (channel.master) {
            m_masterId = channel.id;
            m_masterDb = channel.volumeDb;
            m_masterMuted = channel.muted;
        } else if (!add(channel)) {
            missing.append(channel.name);
        }
    }
    applyAll();
    return missing;
}

bool ObsAudioMixer::add(const AudioChannel &channel)
{
    if (channel.master || channel.device.isEmpty() || strip(channel.id))
        return true;
    const uint32_t outputChannel = freeOutputChannel();
    if (outputChannel >= AudioOutputChannelEnd) {
        qCWarning(lcEngine) << "Sem canal de saída livre para" << channel.name;
        return false;
    }
    std::unique_ptr<Strip> created = createStrip(channel, outputChannel);
    if (!created)
        return false;
    apply(*created);
    const std::lock_guard lock(m_stripsLock);
    m_strips.push_back(std::move(created));
    return true;
}

bool ObsAudioMixer::update(const AudioChannel &channel)
{
    remove(channel.id);
    return add(channel);
}

void ObsAudioMixer::remove(AudioChannelId channel)
{
    const auto found = std::find_if(m_strips.begin(), m_strips.end(),
                                    [channel](const std::unique_ptr<Strip> &each) { return each->id == channel; });
    if (found == m_strips.end())
        return;
    release(**found);
    const std::lock_guard lock(m_stripsLock);
    m_strips.erase(found);
}

uint32_t ObsAudioMixer::freeOutputChannel() const
{
    for (uint32_t candidate = FirstAudioOutputChannel; candidate < AudioOutputChannelEnd; ++candidate) {
        const bool taken = std::any_of(m_strips.cbegin(), m_strips.cend(), [candidate](const std::unique_ptr<Strip> &s) {
            return s->outputChannel == candidate;
        });
        if (!taken)
            return candidate;
    }
    return AudioOutputChannelEnd;
}

void ObsAudioMixer::release(Strip &strip)
{
    obs_volmeter_remove_callback(strip.meter, onMeter, &strip);
    obs_volmeter_detach_source(strip.meter);
    obs_set_output_source(strip.outputChannel, nullptr);
}

void ObsAudioMixer::clear()
{
    for (const std::unique_ptr<Strip> &strip : m_strips)
        release(*strip);
    const std::lock_guard lock(m_stripsLock);
    m_strips.clear();
    m_masterId = NoAudioChannel;
}

void ObsAudioMixer::setVolume(AudioChannelId channel, double db)
{
    if (channel == m_masterId) {
        m_masterDb = db;
        applyAll();
    } else if (Strip *found = strip(channel)) {
        found->volumeDb = db;
        apply(*found);
    }
}

void ObsAudioMixer::setMuted(AudioChannelId channel, bool muted)
{
    if (channel == m_masterId) {
        m_masterMuted = muted;
        applyAll();
    } else if (Strip *found = strip(channel)) {
        found->muted = muted;
        apply(*found);
    }
}

void ObsAudioMixer::setMixes(AudioChannelId channel, uint32_t mixes)
{
    if (Strip *found = strip(channel)) {
        found->mixes = mixes;
        apply(*found);
    }
}

ObsAudioMixer::Strip *ObsAudioMixer::strip(AudioChannelId channel) const
{
    const auto found = std::find_if(m_strips.cbegin(), m_strips.cend(),
                                    [channel](const std::unique_ptr<Strip> &each) { return each->id == channel; });
    return found != m_strips.cend() ? found->get() : nullptr;
}

void ObsAudioMixer::setSettings(const AudioSettings &settings)
{
    m_settings = settings;
    applyMonitorDevice();
    applyAll();
}

void ObsAudioMixer::reapplyMonitoring(const QStringList &devices)
{
    if (!devices.contains(m_settings.monitoringDevice()))
        return;
    applyMonitorDevice();
    // Mesmo id: a libobs não recria os monitores sozinha, e os antigos podem ter morrido
    // com o dispositivo.
    if (m_monitoring)
        obs_reset_audio_monitoring();
    applyAll();
}

void ObsAudioMixer::applyMonitorDevice()
{
    m_monitoring = false;
    const QString id = m_settings.monitoringDevice();
    if (id.isEmpty())
        return;
    // A libobs aceita qualquer id e o monitor só falha no log dela.
    if (!hasOutputDevice(id)) {
        qCWarning(lcEngine) << "Saída de monitoramento não encontrada:" << id;
        return;
    }
    const QByteArray device = id.toUtf8();
    m_monitoring = obs_set_audio_monitoring_device(device.constData(), device.constData());
    if (!m_monitoring)
        qCWarning(lcEngine) << "Saída de monitoramento recusada:" << id;
}

bool ObsAudioMixer::hasOutputDevice(const QString &id)
{
    const QList<DeviceInfo> devices = outputDevices();
    return std::any_of(devices.cbegin(), devices.cend(), [&](const DeviceInfo &device) { return device.id == id; });
}

QList<DeviceInfo> ObsAudioMixer::outputDevices()
{
    QList<DeviceInfo> devices;
    obs_enum_audio_monitoring_devices(
        [](void *data, const char *name, const char *id) {
            static_cast<QList<DeviceInfo> *>(data)->append({QString::fromUtf8(id), QString::fromUtf8(name)});
            return true;
        },
        &devices);
    return devices;
}

// Thread de áudio da libobs: só grava atomics (publishLevels entrega na thread do Qt).
void ObsAudioMixer::onMeter(void *data, const float[], const float peak[], const float[])
{
    auto *strip = static_cast<Strip *>(data);
    strip->leftDb = clampDb(peak[0]);
    strip->rightDb = clampDb(peak[1]);
    strip->measured = true;
}

void ObsAudioMixer::publishLevels() const
{
    bool anyMeasured = false;
    for (const std::unique_ptr<Strip> &strip : m_strips) {
        if (!strip->measured.exchange(false))
            continue;
        anyMeasured = true;
        m_onLevels(strip->id, strip->leftDb.load(), strip->rightDb.load());
    }
    if (anyMeasured)
        reportMaster();
}

void ObsAudioMixer::reportMaster() const
{
    if (m_masterId == NoAudioChannel)
        return;
    float left = SilenceDb;
    float right = SilenceDb;
    // Só o que vai mesmo ao Master: canal com o bit do Master e sem mudo. O medidor da libobs
    // mede a fonte antes do mudo e do roteamento.
    const std::lock_guard lock(m_stripsLock);
    for (const std::unique_ptr<Strip> &strip : m_strips) {
        if (m_masterMuted.load() || strip->muted.load() || !(strip->mixes.load() & AudioMixes::bit(AudioMixes::Master)))
            continue;
        left = std::max(left, strip->leftDb.load());
        right = std::max(right, strip->rightDb.load());
    }
    m_onLevels(m_masterId, left, right);
}

std::unique_ptr<ObsAudioMixer::Strip> ObsAudioMixer::createStrip(const AudioChannel &channel, uint32_t outputChannel)
{
    OBSDataAutoRelease settings = obs_data_create();
    obs_data_set_string(settings, "device_id", channel.device.toUtf8().constData());
    OBSSourceAutoRelease source = obs_source_create_private(ObsPlatformNames::AudioInput,
                                                            channel.name.toUtf8().constData(), settings);
    if (!source) {
        qCWarning(lcEngine) << "Canal de áudio sem fonte:" << channel.name << channel.device;
        return nullptr;
    }

    auto strip = std::make_unique<Strip>();
    strip->owner = this;
    strip->id = channel.id;
    strip->outputChannel = outputChannel;
    strip->volumeDb = channel.volumeDb;
    strip->muted = channel.muted;
    strip->mixes = channel.mixes;
    strip->source = std::move(source);
    strip->meter = obs_volmeter_create(OBS_FADER_LOG);
    obs_volmeter_attach_source(strip->meter, strip->source);
    obs_volmeter_add_callback(strip->meter, onMeter, strip.get());
    // Fonte de áudio só entra na mixagem (gravação, transmissão) se estiver num canal de saída.
    obs_set_output_source(outputChannel, strip->source);
    return strip;
}

void ObsAudioMixer::apply(Strip &strip) const
{
    obs_source_set_volume(strip.source, obs_db_to_mul(static_cast<float>(strip.volumeDb + m_masterDb)));
    obs_source_set_muted(strip.source, strip.muted || m_masterMuted);
    obs_source_set_audio_mixers(strip.source, strip.mixes);
    obs_source_set_sync_offset(strip.source, m_settings.syncOffsetMs * NanosecondsPerMs);
    const uint32_t flags = obs_source_get_flags(strip.source);
    obs_source_set_flags(strip.source, m_settings.mono ? flags | OBS_SOURCE_FLAG_FORCE_MONO
                                                       : flags & ~uint32_t(OBS_SOURCE_FLAG_FORCE_MONO));
    // Ouvir na técnica sem tirar o som da transmissão e da gravação.
    obs_source_set_monitoring_enabled(strip.source, m_monitoring);
}

void ObsAudioMixer::applyAll()
{
    for (const std::unique_ptr<Strip> &strip : m_strips)
        apply(*strip);
}

} // namespace fourclip

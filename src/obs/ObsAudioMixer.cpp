#include "ObsAudioMixer.h"

#include "Logging.h"

#include <QStringList>

#include <algorithm>
#include <cmath>
#include <utility>

namespace take {

namespace {

// Canais de saída da libobs a partir dos quais ficam as fontes de áudio
// (0–5 são usados pelo program, overlays e FTB).
constexpr uint32_t FirstAudioOutputChannel = 10;
constexpr float SilenceDb = -60.0f;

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

QStringList ObsAudioMixer::load(const QList<AudioChannel> &channels)
{
    clear();
    QStringList missing;
    uint32_t outputChannel = FirstAudioOutputChannel;

    for (int index = 0; index < channels.size(); ++index) {
        const AudioChannel &channel = channels.at(index);
        if (channel.master) {
            m_masterIndex = index;
            m_masterDb = channel.volumeDb;
            m_masterMuted = channel.muted;
            continue;
        }
        if (channel.device.isEmpty())
            continue;

        std::unique_ptr<Strip> strip = createStrip(index, channel, outputChannel++);
        if (strip)
            m_strips.push_back(std::move(strip));
        else
            missing.append(channel.name);
    }
    applyAll();
    return missing;
}

void ObsAudioMixer::clear()
{
    for (const std::unique_ptr<Strip> &strip : m_strips) {
        obs_volmeter_remove_callback(strip->meter, onMeter, strip.get());
        obs_volmeter_detach_source(strip->meter);
        obs_set_output_source(strip->outputChannel, nullptr);
    }
    m_strips.clear();
    m_masterIndex = -1;
}

void ObsAudioMixer::setVolume(int channel, double db)
{
    if (channel == m_masterIndex) {
        m_masterDb = db;
        applyAll();
        return;
    }
    for (const std::unique_ptr<Strip> &strip : m_strips) {
        if (strip->index == channel) {
            strip->volumeDb = db;
            apply(*strip);
        }
    }
}

void ObsAudioMixer::setMuted(int channel, bool muted)
{
    if (channel == m_masterIndex) {
        m_masterMuted = muted;
        applyAll();
        return;
    }
    for (const std::unique_ptr<Strip> &strip : m_strips) {
        if (strip->index == channel) {
            strip->muted = muted;
            apply(*strip);
        }
    }
}

void ObsAudioMixer::onMeter(void *data, const float[], const float peak[], const float[])
{
    auto *strip = static_cast<Strip *>(data);
    strip->leftDb = clampDb(peak[0]);
    strip->rightDb = clampDb(peak[1]);
    strip->owner->report(*strip);
    strip->owner->reportMaster();
}

void ObsAudioMixer::report(const Strip &strip) const
{
    m_onLevels(strip.index, strip.leftDb.load(), strip.rightDb.load());
}

void ObsAudioMixer::reportMaster() const
{
    if (m_masterIndex < 0)
        return;
    float left = SilenceDb;
    float right = SilenceDb;
    for (const std::unique_ptr<Strip> &strip : m_strips) {
        left = std::max(left, strip->leftDb.load());
        right = std::max(right, strip->rightDb.load());
    }
    m_onLevels(m_masterIndex, left, right);
}

std::unique_ptr<ObsAudioMixer::Strip> ObsAudioMixer::createStrip(int index, const AudioChannel &channel,
                                                                 uint32_t outputChannel)
{
    OBSDataAutoRelease settings = obs_data_create();
    obs_data_set_string(settings, "device_id", channel.device.toUtf8().constData());
    OBSSourceAutoRelease source = obs_source_create_private("coreaudio_input_capture",
                                                            channel.name.toUtf8().constData(), settings);
    if (!source) {
        qCWarning(lcEngine) << "Canal de áudio sem fonte:" << channel.name << channel.device;
        return nullptr;
    }

    auto strip = std::make_unique<Strip>();
    strip->owner = this;
    strip->index = index;
    strip->outputChannel = outputChannel;
    strip->volumeDb = channel.volumeDb;
    strip->muted = channel.muted;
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
}

void ObsAudioMixer::applyAll()
{
    for (const std::unique_ptr<Strip> &strip : m_strips)
        apply(*strip);
}

} // namespace take

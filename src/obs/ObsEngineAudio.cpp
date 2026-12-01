// Áudio do ObsEngine: canais do mixer (ObsAudioMixer), o Master do 4clip com o limiter
// (ObsMasterBus), mixagens tocando em dispositivos (AudioMixOutputs + ObsAudioTap; o "Solo nos
// fones" com ObsInputAudioTap) e medidores por input (ObsInputMeters). Fora de ObsEngine.cpp
// para não crescer o motor.
#include "ObsAudioTap.h"
#include "ObsDeviceGate.h"
#include "ObsEncoders.h"
#include "ObsEngineParts.h"
#include "ObsInputAudioTap.h"

namespace fourclip {

namespace {

constexpr int MeterIntervalMs = 50; // como os canais do mixer: ~20 lotes por segundo
constexpr int ProbeIntervalMs = 100; // escuta de aparelhos: ~10 leituras por segundo

// FOURCLIP_NO_DEVICES (testes e capturas): canal sem aparelho, como no loadProject.
AudioChannel gated(AudioChannel channel)
{
    if (ObsDeviceGate::devicesDisabled())
        channel.device.clear();
    return channel;
}

} // namespace

void ObsEngine::createAudio(const AudioSinkFactory &sinks)
{
    m_obs->audio = std::make_unique<ObsAudioMixer>(
        [this](AudioChannelId channel, double left, double right) { emit audioLevels(channel, left, right); });
    m_channelMeterTimer.setInterval(MeterIntervalMs);
    connect(&m_channelMeterTimer, &QTimer::timeout, this, [this] { m_obs->audio->publishLevels(); });
    m_channelMeterTimer.start();
    const int sampleRate = m_obs->runtime.audioSampleRate();
    // Fones no Master ouvem o Master do 4clip (depois do limiter); os buses vêm da libobs.
    audio_t *master = m_obs->masterBus->audio();
    m_obs->audioOutputs = std::make_unique<AudioMixOutputs>(
        sinks ? sinks : systemAudioSinks(),
        [sampleRate, master](int mix, AudioRing &ring) {
            return std::make_unique<ObsAudioTap>(ObsEncoders::mixAudio(mix, master), mix, ring, sampleRate);
        },
        sampleRate, [this](InputId input, AudioRing &ring) -> std::unique_ptr<AudioTap> {
            obs_source_t *source = m_obs->scenes.soloSource(input);
            return source ? std::make_unique<ObsInputAudioTap>(source, ring) : nullptr;
        });
    m_meterTimer.setInterval(MeterIntervalMs);
    connect(&m_meterTimer, &QTimer::timeout, this, &ObsEngine::publishInputLevels);
    m_probeTimer.setInterval(ProbeIntervalMs);
    connect(&m_probeTimer, &QTimer::timeout, this, &ObsEngine::publishProbeLevels);
}

void ObsEngine::setMeteredInputs(const QList<InputId> &inputs)
{
    m_obs->meters.setInputs(inputs);
    if (m_obs->meters.isEmpty())
        m_meterTimer.stop();
    else if (!m_meterTimer.isActive())
        m_meterTimer.start();
}

void ObsEngine::publishInputLevels()
{
    emit inputAudioLevels(m_obs->meters.poll([this](InputId input) { return m_obs->scenes.meteredSources(input); }));
}

void ObsEngine::setAudioVolume(AudioChannelId channel, double db)
{
    m_obs->audio->setVolume(channel, db);
}

void ObsEngine::setAudioMuted(AudioChannelId channel, bool muted)
{
    m_obs->audio->setMuted(channel, muted);
}

void ObsEngine::setAudioMixes(AudioChannelId channel, AudioMixes::Mask mixes)
{
    m_obs->audio->setMixes(channel, mixes);
}

void ObsEngine::addAudioChannel(const AudioChannel &channel)
{
    if (!m_obs->audio->add(gated(channel)))
        emit errorOccurred(tr("Sem dispositivo de áudio para: %1.").arg(channel.name));
}

void ObsEngine::updateAudioChannel(const AudioChannel &channel)
{
    if (!m_obs->audio->update(gated(channel)))
        emit errorOccurred(tr("Sem dispositivo de áudio para: %1.").arg(channel.name));
}

void ObsEngine::removeAudioChannel(AudioChannelId channel)
{
    m_obs->audio->remove(channel);
}

QList<AudioInputDevice> ObsEngine::audioInputDevices() const
{
    return ObsDeviceGate::devicesDisabled() ? QList<AudioInputDevice>() : ObsDeviceProbe::devices();
}

void ObsEngine::startDeviceProbe(const QStringList &devices)
{
    if (ObsDeviceGate::devicesDisabled())
        return;
    m_obs->probe.start(devices);
    m_probeTimer.start();
}

void ObsEngine::stopDeviceProbe()
{
    m_probeTimer.stop();
    m_obs->probe.stop();
}

void ObsEngine::publishProbeLevels()
{
    emit deviceProbeLevels(m_obs->probe.poll());
}

QList<DeviceInfo> ObsEngine::audioOutputDevices() const
{
    return ObsAudioMixer::outputDevices();
}

void ObsEngine::setAudioSettings(const AudioSettings &settings)
{
    m_obs->audio->setSettings(settings);
    m_obs->masterBus->setSettings(settings);
}

void ObsEngine::setAudioOutputs(const QList<AudioOutputRoute> &routes)
{
    m_obs->audioOutputs->apply(routes);
}

void ObsEngine::setAudioSolo(const AudioOutputRoute &route, InputId input)
{
    m_obs->audioOutputs->setSolo(route, input);
}

void ObsEngine::reapplyAudioDevices(const QStringList &devices)
{
    m_obs->audio->reapplyMonitoring(devices);
    m_obs->audioOutputs->reopen(devices);
}

QList<AudioOutputRoute> ObsEngine::silentAudioOutputs() const
{
    return m_obs->audioOutputs->silent();
}

int ObsEngine::audioSampleRate() const
{
    return m_obs->runtime.audioSampleRate();
}

} // namespace fourclip

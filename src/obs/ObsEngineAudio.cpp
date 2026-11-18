// Áudio do ObsEngine: canais do mixer (ObsAudioMixer) e mixagens tocando em dispositivos
// (AudioMixOutputs + ObsAudioTap). Fora de ObsEngine.cpp para não crescer o motor.
#include "ObsAudioTap.h"
#include "ObsEngineParts.h"

namespace take {

void ObsEngine::createAudio(const AudioSinkFactory &sinks)
{
    m_obs->audio = std::make_unique<ObsAudioMixer>([this](int channel, double left, double right) {
        QMetaObject::invokeMethod(
            this, [this, channel, left, right] { emit audioLevels(channel, left, right); }, Qt::QueuedConnection);
    });
    const int sampleRate = m_obs->runtime.audioSampleRate();
    m_obs->audioOutputs = std::make_unique<AudioMixOutputs>(
        sinks ? sinks : systemAudioSinks(),
        [sampleRate](int mix, AudioRing &ring) { return std::make_unique<ObsAudioTap>(mix, ring, sampleRate); },
        sampleRate);
}

void ObsEngine::setAudioVolume(int channel, double db)
{
    m_obs->audio->setVolume(channel, db);
}

void ObsEngine::setAudioMuted(int channel, bool muted)
{
    m_obs->audio->setMuted(channel, muted);
}

void ObsEngine::setAudioMixes(int channel, AudioMixes::Mask mixes)
{
    m_obs->audio->setMixes(channel, mixes);
}

QList<DeviceInfo> ObsEngine::audioOutputDevices() const
{
    return ObsAudioMixer::outputDevices();
}

void ObsEngine::setAudioSettings(const AudioSettings &settings)
{
    m_obs->audio->setSettings(settings);
}

void ObsEngine::setAudioOutputs(const QList<AudioOutputRoute> &routes)
{
    m_obs->audioOutputs->apply(routes);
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

} // namespace take

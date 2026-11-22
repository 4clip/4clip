#include "AppController.h"

#include "AudioMixes.h"
#include "AudioModel.h"
#include "AudioRouting.h"
#include "AudioSettingsController.h"
#include "BusOutputUse.h"
#include "Engine.h"
#include "HeadphonesSolo.h"
#include "InputMeterFeed.h"
#include "MultiviewMeters.h"
#include "RecordingController.h"
#include "SampleRateController.h"
#include "StreamingController.h"

namespace take {

// Áudio: o operador mexe no modelo, o motor aplica; o motor mede, o modelo mostra. O
// roteamento para os buses passa pelo AudioRouting (só buses ativos chegam ao motor).
void AppController::createAudio(Engine *engine)
{
    connect(m_audio, &AudioModel::volumeChanged, engine, &Engine::setAudioVolume);
    connect(m_audio, &AudioModel::muteChanged, engine, &Engine::setAudioMuted);
    connect(engine, &Engine::audioLevels, m_audio, &AudioModel::setLevels);
    m_audioRouting = new AudioRouting(engine, m_audio, m_audioSettings, this);
    // Mixagem por destino e na gravação: um bus desligado leva a saída ao Master, e um bus no ar
    // não pode ser desligado.
    m_busOutputUse = new BusOutputUse({m_streaming, m_recording, m_output, m_multiCorder, m_replay}, this);
    connect(m_audioSettings, &AudioSettingsController::busesChanged, m_streaming, &StreamingController::mixesChanged);
    connect(m_audioSettings, &AudioSettingsController::busesChanged, m_recording, &RecordingController::mixesChanged);
    m_headphonesSolo = new HeadphonesSolo(engine, m_inputs, m_audioSettings, this);
    m_sampleRate = new SampleRateController(m_settings, engine->audioSampleRate(), this);
    // Medidores por input (multiview); m_multiview já existe desde createExternalOutputs.
    m_inputMeters = new InputMeterFeed(engine, m_inputs, this);
    new MultiviewMeters({m_multiview, m_switcher, m_inputMeters, m_audio}, this);
}

// Os controladores de saída nascem antes das configurações de áudio; até lá, só o Master.
int AppController::effectiveMix(int mix) const
{
    return m_audioSettings ? m_audioSettings->settings().effectiveMix(mix) : AudioMixes::Master;
}

} // namespace take

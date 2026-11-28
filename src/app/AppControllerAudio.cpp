#include "AppController.h"

#include "AudioChannelChecks.h"
#include "AudioChannelsController.h"
#include "AudioInputProbe.h"
#include "AudioInputWatch.h"
#include "AudioModel.h"
#include "AudioRouting.h"
#include "AudioSettingsController.h"
#include "BusOutputUse.h"
#include "ComputerOutputController.h"
#include "Engine.h"
#include "HeadphonesSolo.h"
#include "InputAudioController.h"
#include "InputAudioState.h"
#include "InputMeterFeed.h"
#include "MultiviewMeters.h"
#include "OnAirWatch.h"
#include "QtMicrophoneAccess.h"
#include "RecordingController.h"
#include "SampleRateController.h"
#include "StreamingController.h"

#include <QAudioDevice>
#include <QMediaDevices>

#include <algorithm>
#include <functional>

namespace fourclip {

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
    m_audioSettings->setBusLock(std::bind_front(&BusOutputUse::deactivationRefusal, m_busOutputUse));
    connect(m_audioSettings, &AudioSettingsController::busesChanged, m_streaming, &StreamingController::mixesChanged);
    connect(m_audioSettings, &AudioSettingsController::busesChanged, m_recording, &RecordingController::mixesChanged);
    m_headphonesSolo = new HeadphonesSolo(engine, m_inputs, m_audioSettings, this);
    m_sampleRate = new SampleRateController(m_settings, engine->audioSampleRate(), this);
    // Medidores por input (multiview); m_multiview já existe desde createExternalOutputs.
    m_inputMeters = new InputMeterFeed(engine, m_inputs, this);
    new MultiviewMeters({m_multiview, m_switcher, m_inputMeters, m_audio}, this);
    createAudioChannels(engine);
    createInputAudio(engine);
    createComputerOutput(engine);
}

// "Som neste computador": a saída padrão vem do sistema (o mesmo id que o QtAudioSink abre).
void AppController::createComputerOutput(Engine *engine)
{
    const auto systemDefault = [] {
        const QAudioDevice device = QMediaDevices::defaultAudioOutput();
        return DeviceInfo{QString::fromUtf8(device.id()), device.description()};
    };
    m_computerOutput = new ComputerOutputController({engine, m_audioSettings, m_settings, systemDefault}, this);
    connect(m_computerOutput, &ComputerOutputController::noticeRaised, this, &AppController::showNotice);
    // Primeira vez neste computador: liga; com mesa ou microfone no preset, o aviso fala de microfonia.
    connect(this, &AppController::projectOpened, m_computerOutput, [this] {
        const QList<AudioChannel> channels = m_audio->channels();
        const bool hasSource = std::any_of(channels.cbegin(), channels.cend(), [](const AudioChannel &channel) {
            return !channel.master && !channel.device.isEmpty();
        });
        m_computerOutput->projectOpened(hasSource);
    });
}

// Faixas de input no mixer: o "som no ar" de cada input e o volume e o modo do som.
void AppController::createInputAudio(Engine *engine)
{
    m_inputSound = new InputAudioState({m_inputs, m_switcher, m_overlays, m_inputMeters}, this);
    m_inputAudio = new InputAudioController({engine, m_inputs, m_inputSound->strips(), m_inputSound, m_settings}, this);
    m_inputAudio->setOnAir(m_onAir->onAir());
    connect(m_onAir, &OnAirWatch::onAirChanged, m_inputAudio, &InputAudioController::setOnAir);
    connect(m_inputAudio, &InputAudioController::noticeRaised, this, &AppController::showNotice);
}

// Canais do mixer criados pelo operador: aparelho de cada canal (desconectado, não encontrado),
// a escuta do popover e as regras de criar, editar e remover.
void AppController::createAudioChannels(Engine *engine)
{
    auto *access = new QtMicrophoneAccess(this);
    m_audioInputWatch = new AudioInputWatch(engine, m_audio, access, this);
    m_audioChannels = new AudioChannelsController(engine, m_audio, m_audioInputWatch, this);
    m_audioInputs = new AudioInputProbe(engine, m_audioInputWatch, access, this);
    m_audioChannelChecks = new AudioChannelChecks({engine, m_audio, m_audioInputWatch, m_audioSettings}, this);
    m_audioChannels->setOnAir(m_onAir->onAir());
    connect(m_onAir, &OnAirWatch::onAirChanged, m_audioChannels, &AudioChannelsController::setOnAir);
    connect(m_audioInputWatch, &AudioInputWatch::noticeRaised, this, &AppController::showNotice);
    connect(m_audioChannels, &AudioChannelsController::noticeRaised, this, &AppController::showNotice);
}

} // namespace fourclip

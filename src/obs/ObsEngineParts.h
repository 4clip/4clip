#pragma once

// Peças do ObsEngine. Fica num cabeçalho próprio (só para os .cpp do ObsEngine) para a ligação
// de áreas inteiras (áudio, teste de desempenho) morar fora de ObsEngine.cpp.

#include "AudioMixOutputs.h"
#include "ObsAudioMixer.h"
#include "ObsDisplays.h"
#include "ObsDraftPreview.h"
#include "ObsEngine.h"
#include "ObsInputMeters.h"
#include "ObsInputScenes.h"
#include "ObsIsoRecorder.h"
#include "ObsLoudness.h"
#include "ObsMasterBus.h"
#include "ObsMediaMonitor.h"
#include "ObsProgramBus.h"
#include "ObsProgramEncoders.h"
#include "ObsRecorder.h"
#include "ObsReplayBuffer.h"
#include "ObsRuntime.h"
#include "ObsShownInputs.h"
#include "ObsSourceFactory.h"
#include "ObsStreamSignals.h"
#include "ObsStreamer.h"
#include "ObsThumbnails.h"
#include "ObsTransitionSet.h"
#include "ObsVideoReset.h"

#include <memory>

#include <util/platform.h>

namespace take {

// Enquanto existe, o "Solo nos fones" solta a fonte do input (ObsInputAudioTap segura uma
// referência forte): em volta de tudo o que refaz ou remove fontes de inputs (rebuild, update,
// remove, setWebPage) ou muda qual fonte o solo escuta (setStreamAudio). Precisa nascer antes da
// chamada a ObsInputScenes: a espera do ObsSourceRelease (câmera, porta do stream) fica lá dentro
// e, com a referência do solo, esgotaria o tempo com a câmera antiga ainda aberta (o crash do
// CoreMediaIO ao abrir a nova). Ao sair, o solo volta já nas fontes novas.
class SoloSuspended
{
public:
    explicit SoloSuspended(AudioMixOutputs *outputs)
        : m_outputs(outputs)
    {
        if (m_outputs)
            m_outputs->suspendSolo();
    }
    ~SoloSuspended()
    {
        if (m_outputs)
            m_outputs->resumeSolo();
    }
    SoloSuspended(const SoloSuspended &) = delete;
    SoloSuspended &operator=(const SoloSuspended &) = delete;

private:
    AudioMixOutputs *m_outputs;
};

// Peças da libobs. A ordem dos membros importa: são destruídos de baixo para cima e o
// runtime (obs_shutdown) precisa ser o último, depois de soltas todas as fontes.
struct ObsEngine::Parts
{
    ObsRuntime runtime;
    // Master do Take (limiter): sai depois de tudo o que se liga ao audio_t dele (fones no
    // Master, encoders, saídas, loudness) e antes do obs_shutdown do runtime.
    std::unique_ptr<ObsMasterBus> masterBus;
    std::unique_ptr<ObsSourceFactory> factory;
    ObsInputScenes scenes;
    ObsInputMeters meters; // medidores por input nas fontes de `scenes`: sai antes delas
    std::unique_ptr<ObsTransitionSet> transitions; // antes do bus: ele usa as fontes daqui
    std::unique_ptr<ObsProgramBus> bus;
    ObsDisplays displays;
    ObsDraftPreview draft{factory, displays}; // prévia do "Adicionar input", fora de `scenes`
    ObsShownInputs shown; // segura cenas de `scenes`: sai antes delas
    std::unique_ptr<ObsThumbnails> thumbnails;
    std::unique_ptr<ObsAudioMixer> audio;
    std::unique_ptr<AudioMixOutputs> audioOutputs; // buses e fones em dispositivos (raw callbacks)
    ObsProgramEncoders encoders; // gravação, replay e MultiCorder seguram referências
    std::unique_ptr<ObsRecorder> recorder;
    std::unique_ptr<ObsStreamer> streamer;
    std::unique_ptr<ObsIsoRecorder> iso;     // views seguram cenas: sai antes das cenas
    std::unique_ptr<ObsReplayBuffer> replay;
    std::unique_ptr<ObsVideoReset> video;
    std::unique_ptr<ObsLoudness> loudness;
    ObsMediaMonitor media;
    ObsStreamSignals streamSignals;
    os_cpu_usage_info_t *cpuUsage = nullptr;

    ~Parts()
    {
        if (cpuUsage)
            os_cpu_usage_info_destroy(cpuUsage);
    }
};

} // namespace take

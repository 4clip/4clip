#pragma once

// Peças do ObsEngine. Fica num cabeçalho próprio (só para os .cpp do ObsEngine) para a ligação
// de áreas inteiras (áudio, teste de desempenho) morar fora de ObsEngine.cpp.

#include "AudioMixOutputs.h"
#include "NdiDiscovery.h"
#include "NdiRuntime.h"
#include "ObsAlwaysOnAudio.h"
#include "ObsMediaResume.h"
#include "ObsAudioMixer.h"
#include "ObsCameraScan.h"
#include "ObsDeviceProbe.h"
#include "ObsDisplays.h"
#include "ObsDraftPreview.h"
#include "ObsFrameDropLog.h"
#include "ObsEngine.h"
#include "ObsInputMeters.h"
#include "ObsInputScenes.h"
#include "ObsIsoRecorder.h"
#include "ObsLoudness.h"
#include "ObsMasterBus.h"
#include "ObsMediaMonitor.h"
#include "ObsNdiOutputs.h"
#include "ObsNdiSource.h"
#include "ObsProgramBus.h"
#include "ObsProgramEncoders.h"
#include "ObsRecorder.h"
#include "ObsReplayBuffer.h"
#include "ObsRuntime.h"
#include "ObsShownInputs.h"
#include "ObsSourcesRebuild.h"
#include "ObsSourceFactory.h"
#include "ObsStreamSignals.h"
#include "ObsStreamer.h"
#include "ObsThumbnails.h"
#include "ObsTransitionSet.h"
#include "ObsVideoReset.h"
#include "ThumbnailRotation.h"

#include <memory>

#include <util/platform.h>

namespace fourclip {

// Peças da libobs. A ordem dos membros importa: são destruídos de baixo para cima e o
// runtime (obs_shutdown) precisa ser o último, depois de soltas todas as fontes.
struct ObsEngine::Parts
{
    ObsRuntime runtime;
    // Runtime do NDI (NDIlib_destroy no fim): logo abaixo do runtime, para sair depois de tudo o
    // que um dia usar a api dele (senders, receivers).
    std::unique_ptr<NdiRuntime> ndiRuntime;
    // As fontes NDI (receivers) são destruídas pela libobs numa thread própria: antes do
    // NDIlib_destroy, espera essa fila esvaziar (tudo abaixo já soltou as fontes).
    struct NdiSourcesDrain
    {
        ~NdiSourcesDrain()
        {
            if (!obs_initialized())
                return;
            obs_wait_for_destroy_queue();
            obs_wait_for_destroy_queue(); // quem soltou na thread de áudio enfileira depois
        }
    } ndiSourcesDrain;
    // Busca de fontes NDI (Adicionar input): usa a api do runtime, sai antes dele.
    std::unique_ptr<NdiDiscovery> ndiDiscovery;
    // Master do 4clip (limiter): sai depois de tudo o que se liga ao audio_t dele (fones no
    // Master, encoders, saídas, loudness) e antes do obs_shutdown do runtime.
    std::unique_ptr<ObsMasterBus> masterBus;
    ObsFrameDropLog frameDrops; // quadros perdidos no log, a cada publishStats
    // Leitura das câmeras em segundo plano: sai antes do runtime (a leitura em andamento usa a
    // libobs) e depois da fábrica, que lê daqui as resoluções guardadas.
    ObsCameraScan cameras;
    std::unique_ptr<ObsSourceFactory> factory;
    ObsInputScenes scenes;
    ObsInputMeters meters; // medidores por input nas fontes de `scenes`: sai antes delas
    std::unique_ptr<ObsAlwaysOnAudio> alwaysOn; // segura fontes de `scenes`: sai antes delas
    std::unique_ptr<ObsMediaResume> mediaResume; // ouve as cenas de `scenes`: sai antes delas
    std::unique_ptr<ObsTransitionSet> transitions; // antes do bus: ele usa as fontes daqui
    std::unique_ptr<ObsProgramBus> bus;
    ObsDisplays displays;
    ObsDraftPreview draft{factory, displays}; // prévia do "Adicionar input", fora de `scenes`
    ObsShownInputs shown; // segura cenas de `scenes`: sai antes delas
    std::unique_ptr<ObsThumbnails> thumbnails;
    ThumbnailRotation thumbnailRotation{ThumbnailRotation::DefaultCardsPerCycle};
    std::unique_ptr<ObsAudioMixer> audio;
    ObsDeviceProbe probe; // escuta de aparelhos, fora das mixagens
    std::unique_ptr<AudioMixOutputs> audioOutputs; // buses e fones em dispositivos (raw callbacks)
    ObsProgramEncoders encoders; // gravação, replay e MultiCorder seguram referências
    std::unique_ptr<ObsRecorder> recorder;
    std::unique_ptr<ObsStreamer> streamer;
    // Saídas NDI: views seguram cenas e os feeds se ligam ao Master; sai antes deles e antes do
    // runtime do NDI (os senders usam a api dele).
    std::unique_ptr<ObsNdiOutputs> ndi;
    std::unique_ptr<ObsIsoRecorder> iso;     // views seguram cenas: sai antes das cenas
    std::unique_ptr<ObsReplayBuffer> replay;
    std::unique_ptr<ObsVideoReset> video;
    std::unique_ptr<ObsLoudness> loudness;
    ObsMediaMonitor media;
    ObsStreamSignals streamSignals;
    os_cpu_usage_info_t *cpuUsage = nullptr;

    // Quem segura fontes de inputs e precisa soltá-las em volta de um rebuild (ObsSourcesRebuild).
    ObsSourcesRebuild::Holders sourceHolders()
    {
        return {audioOutputs.get(), iso.get(), &scenes, ndi.get(), alwaysOn.get()};
    }

    ~Parts()
    {
        if (cpuUsage)
            os_cpu_usage_info_destroy(cpuUsage);
    }
};

} // namespace fourclip

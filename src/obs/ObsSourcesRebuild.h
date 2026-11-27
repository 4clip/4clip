#pragma once

#include "InputId.h"

namespace fourclip {

class AudioMixOutputs;
class ObsAlwaysOnAudio;
class ObsInputScenes;
class ObsIsoRecorder;
class ObsNdiOutputs;

// Em volta de tudo o que refaz, remove ou troca fontes de inputs (rebuild, update, remove,
// setWebPage, setStreamAudio): quem segura uma referência forte à fonte de um input solta antes
// e volta nas fontes novas ao sair. Hoje são o "Solo nos fones" (ObsInputAudioTap) e o WAV do
// MultiCorder (ObsAudioIsoFile), além dos views das saídas NDI (ObsNdiOutputs), que seguram a
// cena do input; o medidor (ObsInputMeters) usa referência fraca e não precisa.
// Precisa nascer antes da chamada a ObsInputScenes: a espera do ObsSourceRelease (câmera, porta
// do stream) fica lá dentro e, com a referência presa, esgotaria o tempo com a fonte antiga
// ainda aberta (o crash do CoreMediaIO ao abrir a câmera nova). Caminho novo que refaz fontes
// usa esta guarda; quem passar a segurar uma fonte entra aqui.
class ObsSourcesRebuild
{
public:
    struct Holders
    {
        AudioMixOutputs *solo = nullptr;
        ObsIsoRecorder *iso = nullptr;
        const ObsInputScenes *scenes = nullptr;
        ObsNdiOutputs *ndi = nullptr;
        ObsAlwaysOnAudio *alwaysOn = nullptr; // a cena dos inputs "Sempre ligado"
    };

    // `input`: o input cujas fontes mudam (o WAV dele solta e volta na fonte nova); NoInput:
    // todos (rebuild), e aí o MultiCorder já foi parado antes.
    ObsSourcesRebuild(const Holders &holders, InputId input);
    ~ObsSourcesRebuild();
    ObsSourcesRebuild(const ObsSourcesRebuild &) = delete;
    ObsSourcesRebuild &operator=(const ObsSourcesRebuild &) = delete;

private:
    Holders m_holders;
    InputId m_input;
};

} // namespace fourclip

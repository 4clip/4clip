#pragma once

#include "InputId.h"

#include <QObject>

#include <obs.hpp>

#include <unordered_map>

namespace fourclip {

class ObsInputScenes;

// A mídia de um input ao entrar e sair do ar, no lugar do "restart_on_activate" da libobs (que
// recomeça ao ativar e para ao desativar). Usada pelos vídeos (ObsMediaResume) e pelos inputs
// "Sempre ligado" (ObsAlwaysOnAudio), ouvindo a cena do input (que só fica ativa no program, numa
// transição ou num overlay):
// - entrou no ar: mídia parada, no fim ou nunca tocada começa do início; pausada continua de onde
//   está; tocando (pelo ▶ fora do ar) segue sem recomeçar;
// - saiu do ar: tocando, pausa (volta de onde parou; o botão de reiniciar recomeça).
// Lista: age no item atual (numa imagem, nada). Os sinais vêm da thread da libobs; a mídia é
// mexida na thread do Qt, conferindo de novo se a cena ainda está (ou não) no ar.
class ObsMediaOnAir
{
public:
    explicit ObsMediaOnAir(const ObsInputScenes &scenes);
    ~ObsMediaOnAir();
    ObsMediaOnAir(const ObsMediaOnAir &) = delete;
    ObsMediaOnAir &operator=(const ObsMediaOnAir &) = delete;

    void watch(InputId input);
    void unwatch(InputId input);

private:
    static void onActivate(void *data, calldata_t *params);
    static void onDeactivate(void *data, calldata_t *params);
    void post(calldata_t *params);
    void changed(const void *scene);
    static void enterAir(obs_source_t *media);

    const ObsInputScenes &m_scenes;
    std::unordered_map<InputId, obs_source_t *> m_watched; // cena do input, sem posse
    QObject m_context; // traz os sinais para a thread do Qt
};

} // namespace fourclip

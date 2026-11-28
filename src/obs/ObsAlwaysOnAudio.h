#pragma once

#include "InputId.h"
#include "ObsMediaOnAir.h"

#include <QSet>

#include <obs.hpp>

#include <unordered_map>
#include <vector>

namespace fourclip {

class ObsInputScenes;

// "Sempre ligado" dos inputs: as fontes com som de cada um ficam numa cena privada num canal de
// saída próprio, então o som delas sai no Master mesmo com o input fora do program. Sem imagem:
// os itens têm escala 0 (o canal é desenhado por cima do program, mas não aparece nada). A libobs
// soma uma vez só a fonte que também está no program (ela marca a fonte repetida na árvore de
// áudio e mistura só a raiz), e a cena manda só para o Master, como as cenas dos inputs.
//
// Como a fonte fica ativa o tempo todo, a mídia do input não pode recomeçar ao ativar: o
// "restart_on_activate" do vídeo fica desligado enquanto o input é "Sempre ligado" (ao abrir o
// preset, nada toca sozinho) e o ObsMediaOnAir faz o papel dele quando o input entra e sai do
// ar (parado começa; tocando pelo ▶ segue de onde está; ao sair, para).
//
// Segura as fontes dos inputs pelos itens da cena: entra no ObsSourcesRebuild (solta antes de as
// fontes serem refeitas e volta nas novas ao sair).
class ObsAlwaysOnAudio
{
public:
    explicit ObsAlwaysOnAudio(const ObsInputScenes &scenes);
    ~ObsAlwaysOnAudio();
    ObsAlwaysOnAudio(const ObsAlwaysOnAudio &) = delete;
    ObsAlwaysOnAudio &operator=(const ObsAlwaysOnAudio &) = delete;

    void setAlwaysOn(InputId input, bool on);
    // Projeto novo: esquece todos (as fontes antigas já foram soltas em release(NoInput)).
    void clear();
    // Solta as fontes de `input` (NoInput: de todos) antes de elas serem refeitas.
    void release(InputId input);
    // Volta nas fontes atuais de todos os inputs marcados.
    void restore();
    // Input apagado: solta e esquece.
    void forget(InputId input);

private:
    void attach(InputId input);
    void detach(InputId input);
    void showScene();
    static void setRestartOnActivate(obs_source_t *source, bool restart);

    const ObsInputScenes &m_scenes;
    OBSSceneAutoRelease m_scene;
    QSet<InputId> m_inputs;
    std::unordered_map<InputId, std::vector<obs_sceneitem_t *>> m_items; // sem posse (da cena)
    bool m_shown = false;
    ObsMediaOnAir m_onAir;
};

} // namespace fourclip

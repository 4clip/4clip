#pragma once

#include "Input.h"
#include "ObsMediaOnAir.h"

#include <QSet>

namespace fourclip {

class ObsInputScenes;

// O vídeo de um input guarda o ponto onde parou: ao sair do ar pausa, ao voltar continua de onde
// estava (parado, no fim ou nunca tocado começa do início; o botão de reiniciar recomeça). A
// igreja passa um vídeo até um ponto e depois volta a ele. A fonte nasce com "restart_on_activate"
// (para não tocar sozinha ao ser criada) e aqui ele é desligado; o ObsMediaOnAir faz o papel dele.
// Listas e Slides não entram: o item da vez troca a fonte, e o ObsSequencePlayer cuida dela.
class ObsMediaResume
{
public:
    explicit ObsMediaResume(const ObsInputScenes &scenes);

    // Input criado ou refeito: o vídeo passa a guardar o ponto; outro tipo sai.
    void follow(const Input &input);
    // Depois de algo que liga o recomeço de novo na fonte (ObsAlwaysOnAudio, ao voltar ao "Segue
    // o vídeo").
    void reapply(InputId input);
    void forget(InputId input);
    // Projeto novo, antes de as cenas antigas saírem.
    void clear();

private:
    void apply(InputId input);

    const ObsInputScenes &m_scenes;
    ObsMediaOnAir m_onAir;
    QSet<InputId> m_videos;
};

} // namespace fourclip

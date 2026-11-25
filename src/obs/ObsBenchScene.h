#pragma once

#include "ObsGpuProfiler.h"
#include "Project.h"

#include <QString>

#include <obs.hpp>

#include <memory>
#include <vector>

namespace fourclip {

// Cena de teste do teste de desempenho, num canvas privado da libobs com vídeo próprio no formato
// testado (obs_canvas_create_private: um mix a mais no laço de render, fora do program; nada do
// que está no ar muda). Duas cenas carregadas — uma imagem cobrindo o quadro, três caixas
// semitransparentes e duas imagens menores, em movimento — com um fade entre elas reiniciado a
// cada segundo, para a GPU desenhar as duas quase o tempo todo, como num evento com transições.
// O vídeo sai na cadência do program (a libobs renderiza todos os mixes no mesmo tique).
// Os canais: marcador de início do ObsGpuProfiler, a transição e o marcador de fim, para medir o
// tempo de GPU da cena sem parar a thread de vídeo.
class ObsBenchScene
{
public:
    // `image`: arquivo de imagem usado nas fontes de imagem.
    ObsBenchScene(const VideoFormat &format, const QString &image);
    ~ObsBenchScene();
    ObsBenchScene(const ObsBenchScene &) = delete;
    ObsBenchScene &operator=(const ObsBenchScene &) = delete;

    bool isValid() const { return m_canvas && video(); }
    video_t *video() const;
    // Tempo de GPU da cena por quadro (ObsGpuProfiler); nulo se a cena não é válida.
    ObsGpuProfiler *gpu() const { return m_gpu.get(); }

    // Move as caixas e as imagens e troca de cena a cada segundo; `seconds` desde o início.
    void animate(double seconds);

private:
    struct Moving
    {
        obs_sceneitem_t *item = nullptr; // a cena segura o item
        float phase = 0.0f;
    };

    void createCanvas();
    void attachChannels();
    void detachChannels();
    void createSources(const QString &image);
    obs_scene_t *buildScene(const char *name, float phase);
    void addMoving(obs_scene_t *scene, obs_source_t *source, float phase, float sizeRatio);

    VideoFormat m_format;
    obs_canvas_t *m_canvas = nullptr;
    OBSSourceAutoRelease m_image;
    std::vector<OBSSourceAutoRelease> m_boxes;
    std::vector<OBSSceneAutoRelease> m_scenes;
    std::vector<Moving> m_moving;
    OBSSourceAutoRelease m_transition;
    std::unique_ptr<ObsGpuProfiler> m_gpu;
    int m_lastSwitch = -1;
};

} // namespace fourclip

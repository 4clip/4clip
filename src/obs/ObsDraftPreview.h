#pragma once

#include "Input.h"
#include "ObsDisplays.h"
#include "ObsInputScenes.h"
#include "ObsSourceFactory.h"
#include "Project.h"

#include <obs.hpp>

#include <memory>
#include <vector>

namespace fourclip {

// Prévia do diálogo "Adicionar input" na libobs: uma cena própria, fora das cenas dos inputs
// (um ObsInputScenes só dela), feita pela mesma fábrica de fontes. Assim o quadro é o que será
// adicionado, mas nada daqui entra no program, preview, overlays, multiview, gravação ou mixer
// (a cena nunca vai a um canal de saída da libobs) e o som fica mudo e sem monitoramento.
//
// Só existe um rascunho: show troca o anterior; clear solta as fontes (a câmera desliga). Os
// displays DisplayTarget::Kind::Draft acompanham sozinhos. Chamar só na thread do Qt.
//
// A fábrica entra pelo ponteiro do dono porque o ObsEngine só a cria depois de a libobs iniciar.
class ObsDraftPreview
{
public:
    ObsDraftPreview(const std::unique_ptr<ObsSourceFactory> &factory, ObsDisplays &displays);
    ~ObsDraftPreview();
    ObsDraftPreview(const ObsDraftPreview &) = delete;
    ObsDraftPreview &operator=(const ObsDraftPreview &) = delete;

    void show(const Input &draft, const VideoFormat &format);
    void clear();

    // Cena da prévia (sem transferir posse) ou nullptr sem rascunho.
    obs_source_t *source() const;
    // Mídia controlável do rascunho (vídeo; na Lista, a do item atual), sem transferir posse;
    // nullptr sem rascunho ou sem mídia. Os comandos de tocar/pausar agem só nela.
    obs_source_t *mediaSource() const;
    // Fonte do rascunho com contador de sinal (Stream), sem transferir posse; nullptr se não tem.
    obs_source_t *probedSource() const;

private:
    static Input previewInput(const Input &draft);
    static void silence(obs_scene_t *scene);
    void followMediaUpdates();
    void startMedia();

    const std::unique_ptr<ObsSourceFactory> &m_factory;
    ObsDisplays &m_displays;
    ObsInputScenes m_scenes;
    std::vector<obs_source_t *> m_media; // mídias do rascunho (a cena as segura)
    bool m_showing = false;
};

} // namespace fourclip

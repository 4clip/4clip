#pragma once

#include "Input.h"
#include "ObsSourceFactory.h"
#include "Project.h"

#include <QList>

#include <obs.hpp>

#include <unordered_map>
#include <vector>

namespace take {

// Uma cena privada da libobs por input. O switcher troca cenas, nunca fontes soltas:
// assim um input pode ter várias camadas (fundo + câmera, fundo + texto) sem que o
// resto do motor saiba disso.
class ObsInputScenes
{
public:
    void rebuild(const QList<Input> &inputs, const ObsSourceFactory &factory, const VideoFormat &format);
    void add(const Input &input, const ObsSourceFactory &factory, const VideoFormat &format);
    // Troca as camadas mantendo a mesma cena: o input continua no ar onde já estava.
    void update(const Input &input, const ObsSourceFactory &factory, const VideoFormat &format);
    void remove(InputId input);
    void clear();

    // Fonte da cena do input (sem transferir posse) ou nullptr se o input não existe.
    obs_source_t *sceneSource(InputId input) const;

private:
    struct Entry
    {
        OBSSceneAutoRelease scene;
        std::vector<ObsLayer> layers;
    };

    static Entry buildScene(const Input &input, const ObsSourceFactory &factory, const VideoFormat &format);
    static void addLayer(obs_scene_t *scene, const ObsLayer &layer, const VideoFormat &format);
    static void removeAllItems(obs_scene_t *scene);
    static void fitInto(obs_sceneitem_t *item, const VideoFormat &format, float margin, obs_bounds_type bounds);
    static void pinTopRight(obs_sceneitem_t *item, const VideoFormat &format);

    std::unordered_map<InputId, Entry> m_entries;
};

} // namespace take

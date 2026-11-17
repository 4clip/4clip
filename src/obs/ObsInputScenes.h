#pragma once

#include "Input.h"
#include "ObsSequencePlayer.h"
#include "ObsSourceFactory.h"
#include "Project.h"

#include <QList>

#include <obs.hpp>

#include <functional>
#include <memory>
#include <unordered_map>
#include <vector>

namespace take {

// Uma cena privada da libobs por input. O switcher troca cenas, nunca fontes soltas:
// assim um input pode ter várias camadas (fundo + câmera, fundo + texto) sem que o
// resto do motor saiba disso. Lista e Slides ganham um ObsSequencePlayer dentro da cena.
class ObsInputScenes
{
public:
    // Posição de uma sequência mudou (thread do Qt).
    using SequenceCallback = std::function<void(InputId input, int index, int count)>;
    // Falha que o operador precisa ver (ex.: PDF que não abre).
    using ErrorCallback = std::function<void(const QString &message)>;

    void setCallbacks(SequenceCallback onSequence, ErrorCallback onError);

    void rebuild(const QList<Input> &inputs, const ObsSourceFactory &factory, const VideoFormat &format);
    void add(const Input &input, const ObsSourceFactory &factory, const VideoFormat &format);
    // Troca as camadas mantendo a mesma cena: o input continua no ar onde já estava.
    void update(const Input &input, const ObsSourceFactory &factory, const VideoFormat &format);
    void remove(InputId input);
    void clear();

    void stepSequence(InputId input, int delta);

    // Fonte da cena do input (sem transferir posse) ou nullptr se o input não existe.
    obs_source_t *sceneSource(InputId input) const;

private:
    struct Entry
    {
        OBSSceneAutoRelease scene;
        std::vector<ObsLayer> layers;
        std::unique_ptr<ObsSequencePlayer> player; // só Lista e Slides
    };

    Entry buildScene(const Input &input, const ObsSourceFactory &factory, const VideoFormat &format) const;
    void fillScene(Entry &entry, const Input &input, const ObsSourceFactory &factory, const VideoFormat &format) const;
    std::unique_ptr<ObsSequencePlayer> makePlayer(obs_scene_t *scene, const Input &input,
                                                  const VideoFormat &format) const;
    QList<MediaItem> slidePages(const Input &input, const VideoFormat &format) const;
    static void addLayer(obs_scene_t *scene, const ObsLayer &layer, const VideoFormat &format);
    static void removeAllItems(obs_scene_t *scene);

    std::unordered_map<InputId, Entry> m_entries;
    SequenceCallback m_onSequence;
    ErrorCallback m_onError;
};

} // namespace take

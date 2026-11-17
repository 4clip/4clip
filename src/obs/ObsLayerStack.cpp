#include "ObsLayerStack.h"

namespace take {
namespace ObsLayerStack {

// TODO(aba Camadas): remover os itens antigos (menos `content`) e adicionar as camadas.
void apply(obs_scene_t *outer, obs_sceneitem_t *content, const QList<InputLayer> &layers,
           const SceneLookup &lookup, const VideoFormat &format)
{
    Q_UNUSED(outer)
    Q_UNUSED(content)
    Q_UNUSED(layers)
    Q_UNUSED(lookup)
    Q_UNUSED(format)
}

} // namespace ObsLayerStack
} // namespace take

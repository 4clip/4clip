#pragma once

#include "RundownCues.h"

#include <QPointer>

namespace airo {

class PluginRegistry;

// Pedidos de plugin na Programação (hinos da fila do Meu Hinário), pelo registro de plugins:
// a consulta InputType::rundownCuesQuery do plugin dono do input dá as ofertas e a ação de
// cada oferta roda com AiroPlugin::runActionWith antes de o item ir ao ar. Oferta sem chave,
// sem rótulo ou com ação que nenhum plugin ativo registrou fica de fora.
class PluginRundownCues final : public RundownCues
{
public:
    explicit PluginRundownCues(PluginRegistry *registry);

    QList<RundownCue> offers(InputId input) const override;
    bool run(InputId input, const RundownCue &cue) override;

private:
    QPointer<PluginRegistry> m_registry;
};

} // namespace airo

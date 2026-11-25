#pragma once

#include "Rundown.h"

#include <QList>

namespace fourclip {

// Quem completa itens da Programação com um pedido ao plugin dono do input (hinos da fila do
// Meu Hinário). O host implementa com os plugins (PluginRundownCues); os testes, com um falso.
class RundownCues
{
public:
    virtual ~RundownCues() = default;
    // Ofertas para o input, em ordem (vazio: nenhuma; input comum ou plugin inativo).
    virtual QList<RundownCue> offers(InputId input) const = 0;
    // Roda o pedido antes de o item ir ao ar. false: recusado (o item não vai ao ar).
    virtual bool run(InputId input, const RundownCue &cue) = 0;
};

} // namespace fourclip

#pragma once

#include "InputId.h"
#include "Rundown.h"

#include <QList>
#include <QVariantList>

namespace fourclip {

class InputModel;
class RundownCues;

// Ofertas de plugin para a Programação (hinos da fila como itens): lista o que o plugin dono do
// input oferece e acrescenta itens com o pedido. A oferta é procurada de novo pela `key` ao
// acrescentar (a fila pode ter mudado com o menu aberto). Quem chama faz o commit.
class RundownCueOffers
{
public:
    RundownCueOffers(Rundown &rundown, const InputModel *inputs);

    // De outro dono; nullptr: nenhuma oferta.
    void setCues(RundownCues *cues) { m_cues = cues; }
    RundownCues *cues() const { return m_cues; }

    // [{key, label}], em ordem; vazio sem ofertas ou input inexistente.
    QVariantList offers(InputId input) const;
    // true: entrou um item.
    bool add(InputId input, const QString &key);
    // Um item por oferta, na ordem. true: entrou pelo menos um.
    bool addAll(InputId input);

private:
    QList<RundownCue> offersFor(InputId input) const;

    Rundown &m_rundown;
    const InputModel *m_inputs = nullptr;
    RundownCues *m_cues = nullptr;
};

} // namespace fourclip

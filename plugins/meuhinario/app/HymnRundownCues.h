#pragma once

#include "InputId.h"

#include <QVariantMap>

namespace take::meuhinario {

class LibraryStore;
class PresentationHub;

// Hinos da fila como itens da Programação do Take (InputType::rundownCuesQuery):
//  - offers: a consulta Actions::RundownCuesQuery. Os hinos da fila da apresentação do input,
//    na ordem, que estão no cache deste computador: {"cues": [{key, label, action, params}]}.
//  - run: a ação Actions::Cue, que o Take roda ao levar o item ao ar (nunca no preview). Abre o
//    hino na apresentação do input, na primeira tela com a letra visível. Se ele já é o hino
//    atual, nada muda (não volta para o começo no meio do hino). Sem rede: hino fora do cache é
//    recusado, porque o resultado precisa ser imediato na hora do corte.
class HymnRundownCues
{
public:
    HymnRundownCues(PresentationHub *hub, const LibraryStore *store);

    QVariantMap offers(InputId input) const;
    // false: input sem apresentação do plugin, id inválido ou hino fora do cache.
    bool run(InputId input, const QVariantMap &params);
    // O input de uma consulta ({"input": id}); NoInput se não veio.
    static InputId inputOf(const QVariantMap &params);

private:
    PresentationHub *m_hub = nullptr;
    const LibraryStore *m_store = nullptr;
};

} // namespace take::meuhinario

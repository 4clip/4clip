#pragma once

#include "InputId.h"

#include <QVariantMap>

namespace fourclip::meuhinario {

class LibraryStore;
class Presentation;
class PresentationHub;

// Hinos da fila como itens da Programação do 4clip (InputType::rundownCuesQuery):
//  - offers: a consulta Actions::RundownCuesQuery. Os hinos da fila da apresentação do input,
//    na ordem, que estão no cache deste computador: {"cues": [{key, label, action, params}]}.
//  - run: a ação Actions::Cue, que o 4clip roda ao levar o item ao ar (nunca no preview). Abre o
//    hino na apresentação do input, na primeira tela com a letra visível. Se ele já é o hino
//    atual, visível e no meio da letra, nada muda (não volta para o começo no meio do hino);
//    oculto ou na tela final, recomeça (repetir o hino no roteiro). Sem rede: hino fora do cache é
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
    static bool continues(const Presentation &show, int hymnId);

    PresentationHub *m_hub = nullptr;
    const LibraryStore *m_store = nullptr;
};

} // namespace fourclip::meuhinario

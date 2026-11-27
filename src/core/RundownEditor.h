#pragma once

#include "Rundown.h"

#include <QList>
#include <QString>

#include <functional>

namespace fourclip {

// Regras de edição da programação, sobre um Rundown de outro dono. Todo método devolve se
// algo mudou e deixa a programação válida (normalize):
//  - itens de um bloco ficam sempre seguidos; um bloco partido ao meio vira dois (o pedaço
//    de trás ganha um bloco novo com o mesmo nome e o mesmo "avançar sozinho", sem a hora
//    marcada, que continua só no da frente);
//  - bloco sem itens deixa de existir; ids repetidos ou inválidos ganham id novo.
class RundownEditor
{
public:
    explicit RundownEditor(Rundown &rundown);

    // Item novo no fim, fora de bloco; `cue` vazio na maioria (hino da fila: com o pedido).
    RundownItemId add(InputId input, const RundownCue &cue = {});
    bool remove(const QList<RundownItemId> &ids);
    // Tira os itens cujos inputs não existem mais.
    bool keepInputs(const std::function<bool(InputId)> &exists);

    // Leva o item para antes do item que está em `toIndex` (fim: items.size()).
    // `block` é o bloco pedido: vale se um vizinho no destino for desse bloco. Entre dois itens
    // do mesmo bloco, o item entra nesse bloco, seja qual for o pedido (não parte o bloco).
    bool move(RundownItemId id, int toIndex, RundownBlockId block);
    // Soltar um item sobre outro: junta ao bloco do alvo ou cria um bloco (`newBlockName`)
    // com os dois. O item fica colado ao alvo, do lado de onde veio. Os dois já no mesmo
    // bloco: o item passa para o outro lado do alvo (trocar a ordem dentro do bloco).
    bool dropOn(RundownItemId dragged, RundownItemId target, const QString &newBlockName);
    // Leva o bloco inteiro para antes do item em `toIndex` (fim: items.size()). Destino no
    // meio de outro bloco: vai para antes desse bloco (blocos nunca se misturam).
    bool moveBlock(RundownBlockId id, int toIndex);
    // Agrupa num bloco novo. Itens não consecutivos são juntados logo depois do primeiro
    // selecionado, na ordem em que estavam (decisão de UX: selecionar e agrupar sempre agrupa).
    RundownBlockId group(const QList<RundownItemId> &ids, const QString &name);
    // Tira os itens dos seus blocos; tirar do meio parte o bloco em dois.
    bool ungroup(const QList<RundownItemId> &ids);

    bool renameBlock(RundownBlockId id, const QString &name);
    bool setAutoAdvance(RundownBlockId id, bool enabled);
    // Minutos desde a meia-noite; NoFixedMinute tira a hora marcada.
    bool setFixedMinute(RundownBlockId id, int minute);
    bool setEndMinute(RundownBlockId id, int minute);
    bool setItemFixedMinute(RundownItemId id, int minute);
    bool setPlannedMs(RundownItemId id, int plannedMs);
    // 0 tira o limite (o item fica no ar até o operador trocar).
    bool setAirLimitMs(RundownItemId id, int limitMs);
    // NoInput desliga o canal no item. O item não pode ser overlay de si mesmo.
    bool setOverlay(RundownItemId id, int channel, InputId input);
    bool setStartMinute(int minute);

    void normalize();

private:
    QList<int> sortedIndexes(const QList<RundownItemId> &ids) const;
    RundownBlockId resolveBlock(int index, RundownBlockId requested) const;
    RundownBlockId createBlock(const QString &name);
    RundownItem *find(RundownItemId id);
    void fixIds();
    void splitBrokenBlocks();
    void dropEmptyBlocks();

    Rundown &m_rundown;
};

} // namespace fourclip

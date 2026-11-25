#pragma once

#include "InputId.h"

#include <QList>

namespace fourclip {

// Um passo de reordenação: levar o input para `position` da grade completa (aba Todos).
struct GridMove
{
    InputId input = NoInput;
    int position = 0;
    bool operator==(const GridMove &) const = default;
};

// Arrastar cartões para outra posição da grade, inclusive numa aba filtrada.
//
// `all` é a grade completa; `visible`, os cartões que o operador vê (aba atual + busca), na
// mesma ordem relativa. Soltar na posição `dropIndex` de `visible` (0..visible.size()) põe os
// `moving` (na ordem da grade) logo antes do cartão visível que estava ali. Soltar depois do
// último cartão visível põe o grupo logo depois desse último, e não no fim da grade: numa aba
// filtrada o que importa é a ordem entre os cartões que o operador está vendo, e os inputs que
// estão escondidos não pulam de lugar.
//
// O resultado são passos para aplicar em sequência com InputModel::move (vazio se nada muda).
class GridReorder
{
public:
    GridReorder(QList<InputId> all, const QList<InputId> &visible);

    QList<GridMove> plan(const QList<InputId> &moving, int dropIndex) const;

private:
    struct Anchor
    {
        InputId input = NoInput;
        bool after = false; // depois do input (fim da aba) em vez de antes
    };

    Anchor anchorFor(const QList<InputId> &moving, int dropIndex) const;
    QList<InputId> inGridOrder(const QList<InputId> &moving) const;

    QList<InputId> m_all;
    QList<InputId> m_visible;
};

} // namespace fourclip

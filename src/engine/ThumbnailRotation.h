#pragma once

#include <QList>

namespace fourclip {

// Quais miniaturas desenhar em cada ciclo. Desenhar uma miniatura é desenhar a cena inteira do
// input de novo, com o contexto gráfico da libobs preso: com muitos inputs numa GPU integrada,
// fazer todas a cada ciclo engasga o vídeo e a interface. As chaves fixas (negativas: program,
// preview, rascunho) entram sempre; as dos cartões revezam, no máximo `cardsPerCycle` por ciclo.
class ThumbnailRotation
{
public:
    // Com 6 inputs ou menos, todos a cada ciclo; com mais, revezam.
    static constexpr int DefaultCardsPerCycle = 6;

    explicit ThumbnailRotation(int cardsPerCycle);

    // As chaves deste ciclo, na ordem de `keys`. Chamar uma vez por ciclo.
    QList<int> next(const QList<int> &keys);

private:
    int m_cardsPerCycle;
    qsizetype m_cursor = 0; // próximo cartão da vez (índice entre os cartões)
};

} // namespace fourclip

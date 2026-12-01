#pragma once

#include <QList>

namespace fourclip {

// Quais miniaturas desenhar em cada ciclo, e de quanto em quanto tempo. Desenhar uma miniatura é
// desenhar a cena inteira do input de novo: com muitos inputs numa GPU integrada, fazer todas a
// cada ciclo engasga o vídeo e a interface. Os cartões andam a 5 por segundo e revezam, no
// máximo `cardsPerCycle` por vez.
//
// As chaves fixas (negativas: program, preview, rascunho) só são pedidas quando a miniatura faz
// o papel do vídeo: com um diálogo aberto, a janela nativa do monitor some e a miniatura fica no
// lugar dela. Aí elas andam a ~30 por segundo (a 5, o program parecia travado), e os cartões
// continuam a 5.
class ThumbnailRotation
{
public:
    // Com 6 inputs ou menos, todos a cada ciclo; com mais, revezam.
    static constexpr int DefaultCardsPerCycle = 6;
    static constexpr int CardIntervalMs = 200;
    static constexpr int MonitorIntervalMs = 33;
    // No ritmo rápido, os cartões entram a cada tantos ciclos (6 × 33 ms ≈ 5 por segundo).
    static constexpr int CyclesPerCard = CardIntervalMs / MonitorIntervalMs;

    explicit ThumbnailRotation(int cardsPerCycle);

    // De quanto em quanto tempo chamar `next`: rápido enquanto há chave fixa pedida.
    static int intervalFor(const QList<int> &keys);
    // As chaves deste ciclo, na ordem de `keys`. Chamar uma vez por ciclo, no intervalo acima.
    QList<int> next(const QList<int> &keys);

private:
    QList<int> nextCards(const QList<int> &cards);
    bool cardsDue(bool fast);

    int m_cardsPerCycle;
    qsizetype m_cursor = 0;                // próximo cartão da vez (índice entre os cartões)
    int m_cyclesSinceCards = CyclesPerCard; // ciclos desde os últimos cartões (o primeiro ciclo leva)
};

} // namespace fourclip

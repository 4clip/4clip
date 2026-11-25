#pragma once

#include <QList>

namespace fourclip::meuhinario {

// Fila de hinos do evento (ids, na ordem em que serão cantados). Classe de valor; quem
// protege o hino atual de sair da fila é a Presentation.
class HymnQueue
{
public:
    HymnQueue() = default;
    explicit HymnQueue(const QList<int> &ids);

    const QList<int> &ids() const { return m_ids; }
    bool contains(int hymnId) const { return m_ids.contains(hymnId); }
    int idAt(int index) const;

    // Acrescenta no fim; ids inválidos (≤ 0) e repetidos são ignorados (devolve false).
    bool enqueue(int hymnId);
    bool remove(int index);
    bool move(int from, int to);
    // Id `delta` posições depois (ou antes) de `hymnId`; 0 se `hymnId` não está na fila ou
    // se a posição cai fora dela.
    int neighbour(int hymnId, int delta) const;

private:
    bool isValidIndex(int index) const { return index >= 0 && index < m_ids.size(); }

    QList<int> m_ids;
};

} // namespace fourclip::meuhinario

#pragma once

#include "Passage.h"

#include <QList>

namespace fourclip::biblia {

// "LEITURAS DE HOJE": as passagens do evento, na ordem. Classe de valor; quem impede de tirar a
// passagem atual é quem passa `current` (a BibleReading).
class ReadingQueue
{
public:
    const QList<Passage> &items() const { return m_items; }
    int size() const { return int(m_items.size()); }
    bool isEmpty() const { return m_items.isEmpty(); }
    // Passagem inválida se `index` está fora da fila.
    Passage at(int index) const;
    // -1 se não está na fila.
    int indexOf(const Passage &passage) const { return int(m_items.indexOf(passage)); }

    // Acrescenta no fim e devolve a posição; se já está na fila, devolve a posição que já tinha.
    // Passagem inválida: -1.
    int add(const Passage &passage);
    // Recusa índice fora da fila e o índice `current` (a passagem que está sendo lida).
    bool remove(int index, int current);
    bool move(int from, int to);

private:
    bool isValidIndex(int index) const { return index >= 0 && index < m_items.size(); }

    QList<Passage> m_items;
};

} // namespace fourclip::biblia

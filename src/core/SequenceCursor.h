#pragma once

#include <QList>

namespace fourclip {

// Navegação de uma sequência (Lista/Playlist, Slides): posição atual, próximo e anterior,
// repetir no fim e ordem aleatória. Lógica pura, usada pelos motores.
class SequenceCursor
{
public:
    // shuffle embaralha a ordem de reprodução; seed fixa permite testes previsíveis (0 = aleatório).
    void reset(int count, bool loop, bool shuffle = false, unsigned int seed = 0);

    int count() const { return int(m_order.size()); }
    bool isEmpty() const { return m_order.isEmpty(); }
    // Posição na ordem de reprodução (0 = primeiro tocado).
    int position() const { return m_position; }
    // Índice do item na lista original que está na posição atual; -1 se vazia.
    int currentItem() const;

    // Anda delta posições. No fim (ou antes do começo) volta à outra ponta se `loop`;
    // senão fica parado na ponta e devolve false.
    bool step(int delta);
    // O item que step(delta) mostraria, sem andar; -1 se não há (ponta sem `loop`, lista vazia).
    // Para ler antes a próxima imagem (e a anterior) da Lista e dos Slides.
    int itemAt(int delta) const;

private:
    int positionAfter(int delta) const; // -1 fora da lista
    QList<int> m_order;
    int m_position = 0;
    bool m_loop = false;
};

} // namespace fourclip

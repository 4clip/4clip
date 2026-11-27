#pragma once

#include "HymnQueue.h"
#include "MeuHinarioTypes.h"
#include "Slides.h"

#include <QVariantMap>

namespace fourclip::meuhinario {

// O que está sendo cantado: hino atual, posição, letra visível ou oculta e fila do evento.
//
// Vários inputs mostram a mesma apresentação com linhas por tela (`lps`) diferentes (telão
// com 4, câmera com 2). Por isso a posição é guardada como (estrofe, linha) e cada input a
// converte para a sua tela: a tela dele é a última cuja (verse, offset) não passa da posição,
// ou seja, a que contém aquela linha. Classe de valor, sem QObject.
class Presentation
{
public:
    const Hymn &hymn() const { return m_hymn; }
    // Troca de hino e volta para a primeira tela.
    void setHymn(const Hymn &hymn);
    // Atualiza os dados do hino (ex.: depois de buscar pelo id salvo no preset). Mesmo id:
    // mantém a posição; outro id: igual a setHymn.
    void updateHymn(const Hymn &hymn);

    // Troca de hino e mostra a primeira tela com a letra visível: como começa um hino escolhido
    // (fila, primeiro hino de um input novo, prévia do "Adicionar input").
    void startHymn(const Hymn &hymn)
    {
        setHymn(hymn);
        m_visible = true;
    }
    // Como startHymn, começando na estrofe `verse` (Presentation::verse, ex.: a escolhida no
    // "Adicionar input") quando o hino tem essa estrofe com letra; senão (inexistente, tela final,
    // negativa), na primeira tela. Devolve a estrofe em que ficou.
    int startHymnAt(const Hymn &hymn, int verse);

    bool visible() const { return m_visible; }
    void setVisible(bool visible) { m_visible = visible; }
    // A letra aparece no quadro (há hino e ele não está oculto); senão, só o fundo.
    bool showsLyrics() const { return m_visible && m_hymn.id > 0; }

    int verse() const { return m_verse; }
    int offset() const { return m_offset; }

    QList<Slide> slides(int linesPerSlide) const;
    int slideCount(int linesPerSlide) const;
    // Tela atual na granularidade de `linesPerSlide`; -1 se o hino não tem telas.
    int slideIndex(int linesPerSlide) const;
    // Tela atual; sem telas, uma tela `end` vazia.
    Slide currentSlide(int linesPerSlide) const;
    // Na última tela do hino (a `end` vazia do fim), em qualquer `linesPerSlide`.
    bool atFinalScreen() const;

    // Anda `delta` telas (±1) na granularidade de `linesPerSlide`. Para nas pontas: fora da
    // lista devolve false e não muda nada. A última tela é a `end` (vazia).
    bool step(int delta, int linesPerSlide);
    // Uma seta (±1) faria algo, para habilitar ‹ e › como nos Slides: com a letra oculta, a
    // primeira seta só a mostra (PresentationHub); visível, anda se não está na ponta. Sem hino,
    // nunca.
    bool canStep(int delta, int linesPerSlide) const;
    void jumpTo(int verse, int offset);
    void first() { jumpTo(0, 0); }
    // "Reiniciar" faria algo: há hino e a tela atual não é a primeira.
    bool canFirst(int linesPerSlide) const { return m_hymn.id > 0 && slideIndex(linesPerSlide) > 0; }

    const QList<int> &queue() const { return m_queue.ids(); }
    void setQueue(const QList<int> &hymnIds) { m_queue = HymnQueue(hymnIds); }
    bool enqueue(int hymnId) { return m_queue.enqueue(hymnId); }
    // Não tira o hino atual da fila (devolve false).
    bool remove(int index);
    bool move(int from, int to) { return m_queue.move(from, to); }
    // Próximo (+1) ou anterior (-1) hino da fila a partir do atual; 0 se não há.
    int neighbour(int delta) const { return m_queue.neighbour(m_hymn.id, delta); }

    // Estado para o preset: {hymnId, verse, offset, visible, queue}. O texto do hino não vai:
    // quem carrega busca o Hymn pelo id e chama updateHymn.
    QVariantMap toMap() const;
    static Presentation fromMap(const QVariantMap &map);

private:
    void moveTo(const Slide &slide);

    Hymn m_hymn;
    int m_verse = 0;
    int m_offset = 0;
    bool m_visible = false;
    HymnQueue m_queue;
};

} // namespace fourclip::meuhinario

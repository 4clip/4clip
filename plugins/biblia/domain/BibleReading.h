#pragma once

#include "BibleSlides.h"
#include "Passage.h"
#include "ReadingQueue.h"

#include <QList>
#include <QVariantMap>

namespace fourclip::biblia {

// O que está sendo lido, compartilhado por todos os inputs Bíblia do preset: passagem atual,
// posição, texto visível ou oculto e a fila do evento.
//
// Cada input divide a passagem em telas do seu jeito (um versículo por tela ou juntando, com ou
// sem divisão). Por isso a posição é guardada como (versículo, parte) e cada input acha a sua
// tela: a última cuja (firstVerse, part) não passa da posição. Classe de valor, sem QObject; não
// conhece o texto (quem tem o pacote monta as telas e as passa aqui).
class BibleReading
{
public:
    const Passage &passage() const { return m_passage; }
    int verse() const { return m_verse; }
    int part() const { return m_part; }
    bool visible() const { return m_visible; }
    void setVisible(bool visible) { m_visible = visible; }
    const ReadingQueue &queue() const { return m_queue; }

    // Põe na fila (se ainda não está), vai para o começo da passagem e mostra ou oculta.
    // Passagem inválida: false, nada muda.
    bool open(const Passage &passage, bool show);
    // Anda `delta` telas (±1) nas `screens` de um input. Para nas pontas (false, nada muda).
    // Oculta, o primeiro passo para a frente só mostra a tela atual; para trás anda sem mostrar.
    bool step(int delta, const QList<BibleScreen> &screens);
    // Volta à primeira tela; false se não há telas.
    bool first(const QList<BibleScreen> &screens);
    // Vai para o versículo `number` da passagem; fora dela, false.
    bool jumpToVerse(int number);
    // Tela de `screens` que mostra a posição atual; -1 sem telas.
    int screenIndex(const QList<BibleScreen> &screens) const;

    // Fila. Não tira a passagem atual.
    int enqueue(const Passage &passage) { return m_queue.add(passage); }
    bool removeFromQueue(int index) { return m_queue.remove(index, m_queue.indexOf(m_passage)); }
    bool moveInQueue(int from, int to) { return m_queue.move(from, to); }
    // Abre a passagem `delta` posições depois (ou antes) da atual na fila, no começo dela e com
    // a mesma visibilidade. Sem passagem atual, +1 abre a primeira. Fora da fila, false.
    bool openQueued(int delta);

    // {passage, verse, part, visible, queue}: o que o input guarda no preset.
    QVariantMap toMap() const;
    static BibleReading fromMap(const QVariantMap &map);

    bool operator==(const BibleReading &other) const;

private:
    void moveTo(const BibleScreen &screen);

    Passage m_passage;
    int m_verse = 0;
    int m_part = 0;
    bool m_visible = false;
    ReadingQueue m_queue;
};

} // namespace fourclip::biblia

#pragma once

#include "Rundown.h"

#include <QObject>
#include <QPointer>

namespace fourclip {

class InputModel;
class RundownCues;
class SwitcherController;

// Qual item da programação está no ar e em preview, qual é o próximo, e o "avançar sozinho".
// O switcher só conhece inputs; um mesmo input pode aparecer em vários itens. Por isso:
//  - item mandado ao preview pela programação é o item em preview; se o operador muda o preview
//    por fora, vale o próximo item com aquele input depois do que está no ar;
//  - quando o preview vai ao ar, o item em preview passa a ser o item no ar;
//  - fim de mídia (MediaState::Ended) do item no ar, num bloco com "avançar sozinho": o próximo
//    item do mesmo bloco vai ao ar (Quick Play). No último item do bloco a programação para.
// Item com pedido a plugin (RundownCue): o pedido roda ao levar ao ar, antes do Quick Play, e
// nunca no preview (o telão por saída externa mostraria a troca sem o operador cortar). Pedido
// recusado: o item não vai ao ar e sai cueRefused. Item cujo input já está no program (dois
// hinos seguidos no mesmo input): só o pedido roda e o item vira o no ar, sem preview nem
// transição (o conteúdo troca no ar, como o ‹ › do hino).
class RundownPlayback : public QObject
{
    Q_OBJECT

public:
    RundownPlayback(const Rundown &rundown, const InputModel *inputs, SwitcherController *switcher,
                    QObject *parent = nullptr);

    RundownItemId onAir() const { return m_onAir; }
    RundownItemId preview() const { return m_preview; }
    // Depois do item no ar; sem item no ar, o primeiro da programação.
    RundownItemId next() const;

    // Quem roda os pedidos dos itens (de outro dono; nullptr: itens com pedido não vão ao ar).
    void setCues(RundownCues *cues) { m_cues = cues; }

    void cue(RundownItemId id); // input do item no preview
    // Pedido do item, preview + Quick Play, como o duplo clique na grade. false: não foi ao ar.
    bool take(RundownItemId id);
    // A programação mudou (itens apagados, ordem): revalida os itens marcados.
    void rundownChanged();
    // Outra programação aberta: esquece no ar, preview e avanços (os ids de item se repetem).
    void reset();

signals:
    void changed();
    void cueRefused(fourclip::RundownItemId id);

private:
    bool runCue(RundownItemId id);
    void markOnAir(RundownItemId id);
    RundownItemId match(InputId input, RundownItemId preferred) const;
    void followProgram();
    void followPreview();
    void onInputDataChanged(const QModelIndex &top, const QModelIndex &bottom, const QList<int> &roles);
    void advanceIfEnded();
    void setMarks(RundownItemId onAir, RundownItemId preview);

    const Rundown &m_rundown;
    const InputModel *m_inputs = nullptr;
    QPointer<SwitcherController> m_switcher;
    RundownCues *m_cues = nullptr;
    RundownItemId m_onAir = NoRundownItem;
    RundownItemId m_preview = NoRundownItem;
    RundownItemId m_previousOnAir = NoRundownItem;
    RundownItemId m_advancedFrom = NoRundownItem; // um avanço por fim de mídia
};

} // namespace fourclip

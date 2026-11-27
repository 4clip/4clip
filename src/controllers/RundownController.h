#pragma once

#include "Rundown.h"
#include "RundownCueOffers.h"
#include "RundownOverlayCues.h"
#include "RundownProblem.h"
#include "RundownSelection.h"

#include <QObject>
#include <QtQml/qqmlregistration.h>

namespace fourclip {

class InputModel;
class OverlayController;
class RundownAirTimer;
class RundownCues;
class RundownDetails;
class RundownModel;
class RundownPlayback;
class RundownSchedule;
class SwitcherController;

// Programação (roteiro do evento) para o QML (App.rundown): edita com o mouse (adicionar,
// arrastar para reordenar, soltar sobre outro para agrupar, selecionar e agrupar), e manda
// itens ao preview e ao ar. As regras estão nas peças que ele compõe e que têm teste:
// RundownEditor (edição), RundownSelection (seleção), RundownPlayback (no ar, próximo e
// avançar sozinho), RundownModel (o que a tela mostra), RundownCueOffers (ofertas de plugin:
// hinos da fila como itens), RundownProblem (aviso de pedido recusado), RundownSchedule
// (horas marcadas), RundownAirTimer (tempo no ar), RundownOverlayCues (overlays do item no ar)
// e RundownDetails (janelas de edição de item e bloco, em App.rundown.details).
// Aqui ficam só as reações ao relógio, cada uma com teste:
//  - hora marcada de item ou bloco: o item (ou o primeiro do bloco) vai ao ar, a não ser que já
//    esteja no ar ou o operador já tenha passado dele (a programação nunca volta sozinha);
//  - hora de fim de bloco com o bloco no ar: o item depois do bloco vai ao ar (nenhum: fica);
//  - tempo no ar acabou e o item continua no ar: o próximo item vai ao ar (nenhum: fica).
// Overlays e tempo no ar só seguem o ar de verdade: editar ou abrir um preset nunca liga
// overlay nem começa a contar. Por ser a fachada do QML, a API pública passa de 12 métodos;
// cada um só valida e repassa.
class RundownController : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("Criado pelo App")
    Q_MOC_INCLUDE("RundownModel.h")
    Q_MOC_INCLUDE("RundownDetails.h")
    Q_PROPERTY(fourclip::RundownModel *items READ items CONSTANT)
    Q_PROPERTY(fourclip::RundownDetails *details READ details CONSTANT)
    Q_PROPERTY(int count READ count NOTIFY changed)
    Q_PROPERTY(QString startTime READ startTime NOTIFY changed)
    Q_PROPERTY(int selectedCount READ selectedCount NOTIFY selectionChanged)
    Q_PROPERTY(bool canUngroup READ canUngroup NOTIFY selectionChanged)
    // Aviso de item que não foi ao ar porque o plugin recusou o pedido; vazio sem aviso.
    Q_PROPERTY(QString problem READ problem NOTIFY problemChanged)

public:
    RundownController(InputModel *inputs, SwitcherController *switcher, OverlayController *overlays,
                      QObject *parent = nullptr);

    void reset(const Rundown &rundown);
    const Rundown &rundown() const { return m_rundown; }

    RundownModel *items() const { return m_model; }
    RundownDetails *details() const { return m_details; }
    RundownSchedule *schedule() const { return m_schedule; }
    RundownAirTimer *airTimer() const { return m_airTimer; }
    int count() const { return int(m_rundown.items.size()); }
    QString startTime() const;
    int selectedCount() const { return int(m_selection.ids().size()); }
    bool canUngroup() const;
    QString problem() const { return m_problem.text(); }
    // O idioma mudou: o aviso aberto é traduzido de novo.
    void retranslate();

    // Quem oferece e roda os pedidos de plugin (de outro dono; nullptr: nenhuma oferta).
    void setCues(RundownCues *cues);

    Q_INVOKABLE void addInput(int inputId);
    // Ofertas do plugin dono do input, em ordem: [{key, label}]. Vazio sem ofertas.
    Q_INVOKABLE QVariantList cueOffers(int inputId) const;
    // Item com a oferta `key`, procurada de novo (a fila pode ter mudado com o menu aberto).
    Q_INVOKABLE void addCue(int inputId, const QString &key);
    // Um item por oferta, na ordem.
    Q_INVOKABLE void addAllCues(int inputId);
    Q_INVOKABLE void dismissProblem();
    Q_INVOKABLE void remove(int itemId);
    Q_INVOKABLE void move(int itemId, int toIndex, int blockId);
    Q_INVOKABLE void dropOn(int itemId, int targetItemId);
    // O bloco inteiro para antes do item em `toIndex` (fim: count).
    Q_INVOKABLE void moveBlock(int blockId, int toIndex);
    // Clique com modificadores do Qt: Cmd/Ctrl marca e desmarca, Shift estende; sem
    // modificador, seleciona só ele e manda o input ao preview.
    Q_INVOKABLE void click(int itemId, int modifiers);
    Q_INVOKABLE void clearSelection();
    Q_INVOKABLE void groupSelected();
    Q_INVOKABLE void ungroupSelected();
    Q_INVOKABLE void renameBlock(int blockId, const QString &name);
    Q_INVOKABLE void setBlockAutoAdvance(int blockId, bool enabled);
    // "19:30". false se o texto não é um horário.
    Q_INVOKABLE bool setStartTime(const QString &text);
    Q_INVOKABLE void take(int itemId);
    Q_INVOKABLE void takeNext();

signals:
    void changed();
    void selectionChanged();
    void problemChanged();

private:
    void showRefusal(RundownItemId id);
    void onPlaybackChanged();
    void startScheduled(RundownItemId id);
    void startScheduledBlock(RundownBlockId id);
    void endScheduledBlock(RundownBlockId id);
    void airLimitExpired(RundownItemId id);
    void clearProblem();
    void commit();
    void updateMarks();
    void dropMissingInputs();
    QString newBlockName() const;

    InputModel *m_inputs = nullptr;
    SwitcherController *m_switcher = nullptr;
    Rundown m_rundown;
    RundownSelection m_selection;
    RundownModel *m_model = nullptr;
    RundownPlayback *m_playback = nullptr;
    RundownSchedule *m_schedule = nullptr;
    RundownDetails *m_details = nullptr;
    RundownAirTimer *m_airTimer = nullptr;
    RundownOverlayCues m_overlayCues;
    RundownCueOffers m_offers;
    RundownProblem m_problem;
    bool m_committing = false; // marcas mudando por edição, não pelo ar
};

} // namespace fourclip

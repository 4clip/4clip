#pragma once

#include "TourDialogGuide.h"
#include "TourRehearsal.h"
#include "TourSteps.h"

#include <QObject>
#include <QPointer>
#include <QString>
#include <QVariantMap>
#include <QtQml/qqmlregistration.h>

namespace fourclip {

class TourCameras;
class TourProgress;
class TrainingSession;

// Tour do primeiro evento (design/mockup/OnboardingTour): nove passos sobre a tela principal,
// num preset de treino (TrainingSession). Os passos de ação avançam sozinhos quando o operador
// faz a ação de verdade (TourProgress); os de informação, com "Entendi". Voltar não desfaz
// nada, e uma ação feita antes da hora pula o passo dela quando o tour chegar lá.
class TourController : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("Criado pelo App")

    Q_PROPERTY(bool active READ active NOTIFY activeChanged)
    // 0 a stepCount - 1, na ordem do mockup.
    Q_PROPERTY(int step READ step NOTIFY stepChanged)
    Q_PROPERTY(int stepCount READ stepCount CONSTANT)
    Q_PROPERTY(fourclip::TourController::StepKind kind READ kind NOTIFY stepChanged)
    // Nome do TourTarget destacado; vazio: cartão no centro, sem recorte.
    Q_PROPERTY(QString target READ target NOTIFY stepChanged)
    // Passo de ação já feito (o operador voltou até ele): o cartão mostra "Avançar".
    Q_PROPERTY(bool actionDone READ actionDone NOTIFY stepChanged)
    // Passo de ação por fazer que o 4clip sabe fazer sozinho: o cartão mostra "Fazer por mim".
    // Falso também durante uma transição (TourRehearsal::canPlay).
    Q_PROPERTY(bool canDoForMe READ canDoForMe NOTIFY canDoForMeChanged)
    // Tipo (InputKind) em que o diálogo "Adicionar input" abre neste passo e que a dica dele pede
    // (sem câmera ligada, a captura de tela no lugar da câmera); -1 fora do tour ou sem sugestão.
    Q_PROPERTY(int suggestedKind READ suggestedKind NOTIFY draftHintChanged)
    // Nenhuma câmera ligada (TourCameras): a captura de tela faz o papel dela, e os textos dos
    // passos falam dela.
    Q_PROPERTY(bool cameraMissing READ cameraMissing NOTIFY cameraMissingChanged)
    // Se o input novo vai direto ao preview; true fora do tour (uso normal).
    Q_PROPERTY(bool newToPreview READ newToPreview NOTIFY draftHintChanged)

public:
    enum StepKind { InfoStep, ActionStep, FinalStep };
    Q_ENUM(StepKind)

    struct Parts
    {
        TrainingSession *training = nullptr;
        TourProgress *progress = nullptr;
        TourCameras *cameras = nullptr;
    };

    explicit TourController(Parts parts, QObject *parent = nullptr);

    bool active() const { return m_active; }
    int step() const { return m_step; }
    static int stepCount() { return TourSteps::Count; }
    StepKind kind() const;
    QString target() const;
    bool actionDone() const;
    bool canDoForMe() const { return m_canDoForMe; }
    int suggestedKind() const { return m_draftHint.suggestedKind; }
    bool newToPreview() const { return m_draftHint.newToPreview; }
    bool cameraMissing() const;

    // Entra no modo treino e mostra o primeiro passo. Recusa com algo no ar.
    Q_INVOKABLE bool start();
    // "Entendi" (informação) ou "Avançar" (ação já feita). Ação por fazer não avança.
    Q_INVOKABLE void next();
    Q_INVOKABLE void back();
    // "Fazer por mim": o TourRehearsal faz a ação do passo de verdade e o tour avança pelo
    // caminho normal (TourProgress). Só em passo de ação por fazer.
    Q_INVOKABLE void doForMe();
    // "Sair do tour": volta ao preset de antes (ou à tela de presets, se não havia).
    Q_INVOKABLE void leave();
    // "Criar meu evento": sai do treino e abre a tela de presets para um preset novo.
    Q_INVOKABLE void finish();
    // Links do último passo: sai do treino (como "Sair do tour") e só então pede a página de
    // Configurações ("atalhos", "transmissao", "api"). O que o operador configurar lá vale para
    // o preset dele, não para o de treino, que some ao sair.
    Q_INVOKABLE void openLink(const QString &page);
    // Dica do diálogo "Adicionar input" para o passo atual com o rascunho `draft`; NoHint fora do
    // tour e nos passos sem diálogo. Muda também com o passo e com as câmeras, que mudam
    // suggestedKind: o binding do QML lê suggestedKind para se refazer.
    Q_INVOKABLE fourclip::TourDialogGuide::Guide addInputHint(const QVariantMap &draft) const;
    // O diálogo "Adicionar input" vai abrir: pergunta de novo se há câmera (a ligada depois do
    // começo do tour vale a partir daqui). Fora do tour, nada (não enumera dispositivos à toa).
    Q_INVOKABLE void refreshCameras();
    // Desenvolvimento (--open=tour:<passo>, capturas): mostra um passo logo depois de start(),
    // com as ações dos passos anteriores feitas pelo TourRehearsal (se houver) e a dele por fazer.
    Q_INVOKABLE void showStep(int step);
    // Opcional (sem ele, showStep só troca de passo e não há "Fazer por mim", como nos testes do
    // tour). Pode ser trocado ou destruído com o tour ativo: canDoForMe acompanha.
    void setRehearsal(TourRehearsal *rehearsal);

    // O operador trocou de preset no meio do tour (tela de presets, modelo, link fourclip://): o
    // novo fica e o treino termina antes de ele entrar (PresetsController::aboutToReplace).
    void abandon();

signals:
    void activeChanged();
    void stepChanged();
    void draftHintChanged();
    void cameraMissingChanged();
    void canDoForMeChanged();
    // O operador chegou ao fim (para não oferecer o tour como novidade de novo).
    void completed();
    // Depois de sair: a tela de presets (sem preset antes) ou a de preset novo.
    void presetsRequested();
    void newPresetRequested();
    // Depois de sair por um link do último passo: a página de Configurações.
    void settingsRequested(const QString &page);
    // start() recusou (algo no ar); o aviso já foi para a janela principal.
    void refused(const QString &message);

private:
    void accomplished(int step);
    void goTo(int step);
    int skipDone(int step) const;
    void stop();
    void updateDraftHint();
    void updateCanDoForMe();

    // O que o diálogo "Adicionar input" usa do passo atual.
    struct DraftHint
    {
        int suggestedKind = TourSteps::NoSuggestedKind;
        bool newToPreview = true;
        bool operator==(const DraftHint &) const = default;
    };

    TrainingSession *m_training = nullptr;
    TourProgress *m_progress = nullptr;
    TourCameras *m_cameras = nullptr;
    QPointer<TourRehearsal> m_rehearsal;
    int m_step = 0;
    bool m_active = false;
    bool m_canDoForMe = false;
    DraftHint m_draftHint;
};

} // namespace fourclip

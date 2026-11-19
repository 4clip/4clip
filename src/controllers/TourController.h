#pragma once

#include "TourRehearsal.h"
#include "TourSteps.h"

#include <QObject>
#include <QPointer>
#include <QString>
#include <QtQml/qqmlregistration.h>

namespace take {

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
    Q_PROPERTY(take::TourController::StepKind kind READ kind NOTIFY stepChanged)
    // Nome do TourTarget destacado; vazio: cartão no centro, sem recorte.
    Q_PROPERTY(QString target READ target NOTIFY stepChanged)
    // Passo de ação já feito (o operador voltou até ele): o cartão mostra "Avançar".
    Q_PROPERTY(bool actionDone READ actionDone NOTIFY stepChanged)

public:
    enum StepKind { InfoStep, ActionStep, FinalStep };
    Q_ENUM(StepKind)

    TourController(TrainingSession *training, TourProgress *progress, QObject *parent = nullptr);

    bool active() const { return m_active; }
    int step() const { return m_step; }
    static int stepCount() { return TourSteps::Count; }
    StepKind kind() const;
    QString target() const;
    bool actionDone() const;

    // Entra no modo treino e mostra o primeiro passo. Recusa com algo no ar.
    Q_INVOKABLE bool start();
    // "Entendi" (informação) ou "Avançar" (ação já feita). Ação por fazer não avança.
    Q_INVOKABLE void next();
    Q_INVOKABLE void back();
    // "Sair do tour": volta ao preset de antes (ou à tela de presets, se não havia).
    Q_INVOKABLE void leave();
    // "Criar meu evento": sai do treino e abre a tela de presets para um preset novo.
    Q_INVOKABLE void finish();
    // Links do último passo: sai do treino (como "Sair do tour") e só então pede a página de
    // Configurações ("atalhos", "transmissao", "api"). O que o operador configurar lá vale para
    // o preset dele, não para o de treino, que some ao sair.
    Q_INVOKABLE void openLink(const QString &page);
    // Desenvolvimento (--open=tour:<passo>, capturas): mostra um passo logo depois de start(),
    // com as ações dos passos anteriores feitas pelo TourRehearsal (se houver) e a dele por fazer.
    Q_INVOKABLE void showStep(int step);
    // Opcional (sem ele, showStep só troca de passo, como nos testes do tour).
    void setRehearsal(TourRehearsal *rehearsal) { m_rehearsal = rehearsal; }

    // O operador trocou de preset no meio do tour (tela de presets, modelo, link take://): o
    // novo fica e o treino termina antes de ele entrar (PresetsController::aboutToReplace).
    void abandon();

signals:
    void activeChanged();
    void stepChanged();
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

    TrainingSession *m_training = nullptr;
    TourProgress *m_progress = nullptr;
    QPointer<TourRehearsal> m_rehearsal;
    int m_step = 0;
    bool m_active = false;
};

} // namespace take

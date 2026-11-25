#pragma once

#include "ObsWsRequests.h"
#include "Transition.h"

#include <QCoreApplication>
#include <QJsonObject>
#include <QPointer>

namespace fourclip {

class TransitionsController;

// Transições do OBS = os 4 botões de transição do 4clip (TransitionsController). A "transição
// atual" do OBS é o botão 1: é a que o Quick Play (e o TriggerStudioModeTransition) usa quando o
// input não tem transição própria. Escolher outra como atual troca ela de lugar com o botão 1,
// sem perder nenhuma. Sem o controlador, nenhuma entrada.
class ObsWsTransitionRequests
{
    Q_DECLARE_TR_FUNCTIONS(ObsWsTransitionRequests)

public:
    // A faixa do OBS para SetCurrentSceneTransitionDuration; o botão ainda limita a
    // TransitionSpec::MinDurationMs..MaxDurationMs.
    static constexpr double MinDurationMs = 50;
    static constexpr double MaxDurationMs = 20000;

    explicit ObsWsTransitionRequests(TransitionsController *transitions);

    void registerIn(ObsWsRequests &table);

    // O transitionKind do OBS para o tipo do 4clip ("fade_transition"...).
    static QString obsKind(TransitionKind kind);
    // {transitionName, transitionUuid} do botão 1; vazio sem o controlador.
    static QJsonObject currentFields(const TransitionsController *transitions);
    // A duração do botão 1 como o OBS a mostra: null quando é fixa (Cut, Stinger).
    static QJsonValue currentDuration(const TransitionsController *transitions);

private:
    ObsWsResult kindList() const;
    ObsWsResult list() const;
    ObsWsResult current() const;
    ObsWsResult setCurrent(const ObsWsRequestData &data);
    ObsWsResult setDuration(const ObsWsRequestData &data);
    // {transitionName, transitionUuid, transitionKind, transitionFixed, transitionConfigurable}
    QJsonObject describe(int index) const;

    QPointer<TransitionsController> m_transitions;
};

} // namespace fourclip

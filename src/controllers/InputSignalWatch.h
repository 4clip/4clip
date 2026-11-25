#pragma once

#include "InputId.h"

#include <QDateTime>
#include <QHash>
#include <QObject>
#include <QPointer>

#include <functional>

namespace fourclip {

class Engine;
class InputModel;

// Sinal dos inputs Stream: leva o que o motor mede ao modelo (papel `signal`) e decide quando o
// sinal caiu e quando voltou (webhooks input.signal_lost / input.signal_restored). Regras:
//   - caiu: estava ao vivo e ficou sem sinal; um input que nunca conectou não "cai";
//   - voltou: depois de cair, ao vivo de novo (mesmo passando por "conectando", como no
//     "Reconectar"), com o tempo que ficou fora; conectar a primeira vez não é "voltou";
//   - falhou: entrou num estado de falha (PortInUse: a porta está com outro programa;
//     AddressMissing: o endereço de "Escutar em" não é deste computador), uma vez por falha:
//     "Reconectar" com a falha ainda lá não avisa de novo, só uma falha depois de o sinal
//     chegar; sair da falha não é "voltou" (o sinal ainda não tinha chegado);
//   - input removido ou projeto reaberto: esquece (nada de "voltou" depois).
class InputSignalWatch : public QObject
{
    Q_OBJECT

public:
    using Clock = std::function<QDateTime()>;

    InputSignalWatch(Engine *engine, InputModel *inputs, Clock clock = {}, QObject *parent = nullptr);

    // O que o motor mediu (Engine::inputSignalChanged). Ids que não estão no modelo (a prévia do
    // rascunho, input já removido) são ignorados.
    void onEngineSignal(int inputId, int signal);

signals:
    void signalLost(int inputId);
    void signalRestored(int inputId, qint64 downtimeMs);
    // `signal`: o estado de falha (InputSignal::reason dá o motivo).
    void signalFailed(int inputId, int signal);

private:
    void noteFailure(int inputId, int signal);
    void forgetMissing();

    QPointer<InputModel> m_inputs;
    Clock m_clock;
    QHash<InputId, QDateTime> m_lostSince;
    QHash<InputId, int> m_failed; // a última falha avisada, até o sinal chegar
};

} // namespace fourclip

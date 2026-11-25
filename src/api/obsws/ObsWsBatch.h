#pragma once

#include "ObsWsCodes.h"
#include "ObsWsRequests.h"

#include <QDeadlineTimer>
#include <QJsonArray>
#include <QJsonObject>
#include <QObject>

#include <functional>
#include <optional>

namespace fourclip {

// Um RequestBatch (op 8) em andamento: {requestId, haltOnFailure, executionType, requests[]}.
// Cada pedido passa pela mesma tabela e permissão de um pedido avulso, com as permissões do token
// na hora dele. SerialRealtime e Parallel rodam em série (o resultado é o mesmo: os pedidos do
// 4clip são instantâneos); SerialFrame não é suportado (cada pedido responde 206). Sleep
// {sleepMillis} só no SerialRealtime, sem travar o laço de eventos e nunca mais curto que o
// pedido. O lote para se a conexão cair ou for fechada pelo servidor (call() devolve nullopt) e
// então não responde nada.
class ObsWsBatch : public QObject
{
    Q_OBJECT

public:
    static constexpr int MaxRequests = 64; // acima disso a conexão fecha com 4005
    static constexpr int MaxSleepMs = 50000;

    struct Parts
    {
        const ObsWsRequests *requests = nullptr;
        // O ObsWsCall da conexão agora; nullopt se ela não pode mais executar nada.
        std::function<std::optional<ObsWsCall>()> call;
    };

    // Por que o lote não pode nem começar (a conexão fecha com este código).
    struct Invalid
    {
        ObsWs::CloseCode code = ObsWs::CloseCode::InvalidDataFieldValue;
        QString reason;
    };

    static std::optional<Invalid> validate(const QJsonObject &data);

    // `data` já passou por validate(). Some sozinho (deleteLater) ao terminar ou parar.
    ObsWsBatch(Parts parts, const QJsonObject &data, QObject *parent);

    void start();

signals:
    // A mensagem op 9 inteira.
    void finished(const QJsonObject &response);

private:
    void runNext();
    // O resultado de um pedido; nullopt se ele é um Sleep que vai continuar o lote depois.
    std::optional<ObsWsResult> run(const QJsonObject &request, const ObsWsCall &call);
    std::optional<ObsWsResult> sleep(const QJsonObject &request, const ObsWsCall &call);
    void wakeUpAfter(int millis, const QJsonObject &request, const QDeadlineTimer &deadline);
    void wakeUp(const QJsonObject &request, const QDeadlineTimer &deadline);
    void record(const QJsonObject &request, const ObsWsResult &result);
    void finish();

    Parts m_parts;
    QJsonValue m_requestId;
    bool m_haltOnFailure = false;
    ObsWs::BatchExecution m_execution = ObsWs::BatchExecution::SerialRealtime;
    QJsonArray m_requests;
    QJsonArray m_results;
    qsizetype m_next = 0;
    bool m_halted = false;
};

} // namespace fourclip

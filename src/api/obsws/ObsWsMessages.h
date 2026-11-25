#pragma once

#include "ObsWsCodes.h"
#include "ObsWsResult.h"

#include <QCoreApplication>
#include <QJsonArray>
#include <QJsonObject>
#include <QJsonValue>

#include <optional>

namespace fourclip {

// Uma mensagem recebida de um cliente: {op, d}.
struct ObsWsMessage
{
    ObsWs::OpCode op = ObsWs::OpCode::Request;
    QJsonObject data;
};

// O que a leitura de uma mensagem deu: a mensagem, ou o código para fechar a conexão.
struct ObsWsParsed
{
    std::optional<ObsWsMessage> message;
    ObsWs::CloseCode closeCode = ObsWs::CloseCode::UnknownReason;
    QString reason;
};

// O que um Identify (op 1) ou Reidentify (op 3) pede, ou o código para fechar.
struct ObsWsIdentify
{
    std::optional<ObsWs::CloseCode> error;
    QString reason;
    QByteArray authentication;      // só no Identify
    std::optional<int> subscriptions; // ausente: o Identify usa All; o Reidentify mantém
};

// Mensagens JSON do obs-websocket 5 (sem rede: o ObsWebSocketServer só transporta). Só JSON em
// texto; o MsgPack (subprotocolo obswebsocket.msgpack) não é aceito.
class ObsWsMessages
{
    Q_DECLARE_TR_FUNCTIONS(ObsWsMessages)

public:
    // op 0, com o desafio de autenticação (o 4clip sempre exige senha).
    static QJsonObject hello(const QString &challenge, const QString &salt);
    // op 2
    static QJsonObject identified();
    // op 5; `intent` é o bit de inscrição do evento.
    static QJsonObject event(int intent, const QString &type, const QJsonObject &data);
    // op 7
    static QJsonObject requestResponse(const QString &type, const QJsonValue &requestId, const ObsWsResult &result);
    // op 9; `results` são de requestResult().
    static QJsonObject batchResponse(const QJsonValue &requestId, const QJsonArray &results);
    // {requestType, requestId?, requestStatus{result, code, comment?}, responseData?}
    static QJsonObject requestResult(const QString &type, const QJsonValue &requestId, const ObsWsResult &result);

    // Texto que não é JSON → 4002; sem op ou d → 4003; tipo errado → 4004; op que um cliente não
    // manda → 4006.
    static ObsWsParsed parse(const QString &text);
    // rpcVersion obrigatório (≠ 1 → 4010); authentication obrigatório (o 4clip sempre exige
    // senha: ausente → 4009); eventSubscriptions opcional. Tipo errado → 4004.
    static ObsWsIdentify identify(const QJsonObject &data);
    static ObsWsIdentify reidentify(const QJsonObject &data);
    // Um Request (op 6) sem requestType ou requestId → 4003; requestType que não é texto → 4004.
    static std::optional<ObsWsParsed> checkRequest(const QJsonObject &data);

private:
    static QJsonObject envelope(ObsWs::OpCode op, const QJsonObject &data);
    static ObsWsParsed failure(ObsWs::CloseCode code, const QString &reason);
    static bool isClientOpCode(int op);
    static ObsWsIdentify refuse(ObsWs::CloseCode code, const QString &reason);
    static bool isInteger(const QJsonValue &value);
};

} // namespace fourclip

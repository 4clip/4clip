#include "ObsWsMessages.h"

#include <QJsonDocument>

#include <cmath>

namespace fourclip {

namespace {

const QString OpKey = QStringLiteral("op");
const QString DataKey = QStringLiteral("d");
const QString RequestIdKey = QStringLiteral("requestId");

} // namespace

QJsonObject ObsWsMessages::hello(const QString &challenge, const QString &salt)
{
    return envelope(ObsWs::OpCode::Hello,
                    {
                        {QStringLiteral("obsWebSocketVersion"), QString(ObsWs::ObsWebSocketVersion)},
                        {QStringLiteral("rpcVersion"), ObsWs::RpcVersion},
                        {QStringLiteral("authentication"),
                         QJsonObject{{QStringLiteral("challenge"), challenge}, {QStringLiteral("salt"), salt}}},
                    });
}

QJsonObject ObsWsMessages::identified()
{
    return envelope(ObsWs::OpCode::Identified, {{QStringLiteral("negotiatedRpcVersion"), ObsWs::RpcVersion}});
}

QJsonObject ObsWsMessages::event(int intent, const QString &type, const QJsonObject &data)
{
    return envelope(ObsWs::OpCode::Event, {
                                              {QStringLiteral("eventType"), type},
                                              {QStringLiteral("eventIntent"), intent},
                                              {QStringLiteral("eventData"), data},
                                          });
}

QJsonObject ObsWsMessages::requestResponse(const QString &type, const QJsonValue &requestId, const ObsWsResult &result)
{
    return envelope(ObsWs::OpCode::RequestResponse, requestResult(type, requestId, result));
}

QJsonObject ObsWsMessages::batchResponse(const QJsonValue &requestId, const QJsonArray &results)
{
    return envelope(ObsWs::OpCode::RequestBatchResponse,
                    {{RequestIdKey, requestId}, {QStringLiteral("results"), results}});
}

QJsonObject ObsWsMessages::requestResult(const QString &type, const QJsonValue &requestId, const ObsWsResult &result)
{
    QJsonObject status{{QStringLiteral("result"), result.ok()}, {QStringLiteral("code"), int(result.code)}};
    if (!result.comment.isEmpty())
        status.insert(QStringLiteral("comment"), result.comment);
    QJsonObject json{{QStringLiteral("requestType"), type}, {QStringLiteral("requestStatus"), status}};
    if (!requestId.isUndefined())
        json.insert(RequestIdKey, requestId);
    if (!result.data.isEmpty())
        json.insert(QStringLiteral("responseData"), result.data);
    return json;
}

ObsWsParsed ObsWsMessages::parse(const QString &text)
{
    QJsonParseError error;
    const QJsonDocument document = QJsonDocument::fromJson(text.toUtf8(), &error);
    if (error.error != QJsonParseError::NoError || !document.isObject())
        return failure(ObsWs::CloseCode::MessageDecodeError, tr("A mensagem não é um objeto JSON."));
    const QJsonObject json = document.object();
    if (!json.contains(OpKey) || !json.contains(DataKey))
        return failure(ObsWs::CloseCode::MissingDataField, tr("A mensagem precisa de \"op\" e \"d\"."));
    const QJsonValue op = json.value(OpKey);
    if (!isInteger(op) || !json.value(DataKey).isObject())
        return failure(ObsWs::CloseCode::InvalidDataFieldType, tr("\"op\" precisa ser um inteiro e \"d\" um objeto."));
    if (!isClientOpCode(op.toInt()))
        return failure(ObsWs::CloseCode::UnknownOpCode, tr("OpCode desconhecido: %1").arg(op.toInt()));
    return {ObsWsMessage{ObsWs::OpCode(op.toInt()), json.value(DataKey).toObject()}, {}, {}};
}

ObsWsIdentify ObsWsMessages::identify(const QJsonObject &data)
{
    const QJsonValue rpcVersion = data.value(QStringLiteral("rpcVersion"));
    const QJsonValue authentication = data.value(QStringLiteral("authentication"));
    if (rpcVersion.isUndefined())
        return refuse(ObsWs::CloseCode::MissingDataField, tr("Falta o rpcVersion."));
    if (!isInteger(rpcVersion))
        return refuse(ObsWs::CloseCode::InvalidDataFieldType, tr("rpcVersion precisa ser um inteiro."));
    if (rpcVersion.toInt() != ObsWs::RpcVersion)
        return refuse(ObsWs::CloseCode::UnsupportedRpcVersion, tr("O 4clip só fala o rpcVersion %1.").arg(ObsWs::RpcVersion));
    if (authentication.isUndefined() || authentication.isNull())
        return refuse(ObsWs::CloseCode::AuthenticationFailed, tr("O 4clip exige senha (authentication)."));
    if (!authentication.isString())
        return refuse(ObsWs::CloseCode::InvalidDataFieldType, tr("authentication precisa ser texto."));
    ObsWsIdentify result = reidentify(data);
    result.authentication = authentication.toString().toLatin1();
    return result;
}

ObsWsIdentify ObsWsMessages::reidentify(const QJsonObject &data)
{
    const QJsonValue subscriptions = data.value(QStringLiteral("eventSubscriptions"));
    if (subscriptions.isUndefined())
        return {};
    if (!isInteger(subscriptions))
        return refuse(ObsWs::CloseCode::InvalidDataFieldType, tr("eventSubscriptions precisa ser um inteiro."));
    return {std::nullopt, {}, {}, subscriptions.toInt()};
}

std::optional<ObsWsParsed> ObsWsMessages::checkRequest(const QJsonObject &data)
{
    if (!data.contains(QStringLiteral("requestType")) || !data.contains(RequestIdKey))
        return failure(ObsWs::CloseCode::MissingDataField, tr("O pedido precisa de requestType e requestId."));
    if (!data.value(QStringLiteral("requestType")).isString())
        return failure(ObsWs::CloseCode::InvalidDataFieldType, tr("requestType precisa ser texto."));
    return std::nullopt;
}

ObsWsIdentify ObsWsMessages::refuse(ObsWs::CloseCode code, const QString &reason)
{
    return {code, reason, {}, std::nullopt};
}

bool ObsWsMessages::isInteger(const QJsonValue &value)
{
    return value.isDouble() && std::trunc(value.toDouble()) == value.toDouble();
}

QJsonObject ObsWsMessages::envelope(ObsWs::OpCode op, const QJsonObject &data)
{
    return {{OpKey, int(op)}, {DataKey, data}};
}

ObsWsParsed ObsWsMessages::failure(ObsWs::CloseCode code, const QString &reason)
{
    return {std::nullopt, code, reason};
}

bool ObsWsMessages::isClientOpCode(int op)
{
    switch (ObsWs::OpCode(op)) {
    case ObsWs::OpCode::Identify:
    case ObsWs::OpCode::Reidentify:
    case ObsWs::OpCode::Request:
    case ObsWs::OpCode::RequestBatch: return true;
    default: return false;
    }
}

} // namespace fourclip

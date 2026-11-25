#include "ClaudeMessages.h"

#include <QJsonArray>
#include <QJsonDocument>

namespace fourclip {

namespace {

enum HttpStatus {
    Ok = 200,
    BadRequest = 400,
    Unauthorized = 401,
    Forbidden = 403,
    TooManyRequests = 429,
    ServerError = 500,
    Overloaded = 529,
};

QJsonObject text(const QString &text)
{
    return {{QStringLiteral("type"), QStringLiteral("text")}, {QStringLiteral("text"), text}};
}

// O estado do 4clip num bloco de texto, para a IA ler os nomes dos inputs e o que está no ar.
QJsonObject contextBlock(const QJsonObject &context)
{
    const QString json = QString::fromUtf8(QJsonDocument(context).toJson(QJsonDocument::Compact));
    return text(QStringLiteral("Estado do 4clip agora (JSON):\n%1").arg(json));
}

QJsonObject toolUse(const AiToolCall &call)
{
    return {{QStringLiteral("type"), QStringLiteral("tool_use")},
            {QStringLiteral("id"), call.id},
            {QStringLiteral("name"), call.name},
            {QStringLiteral("input"), call.input}};
}

QJsonObject toolResult(const AiToolResult &result)
{
    QJsonObject block{{QStringLiteral("type"), QStringLiteral("tool_result")},
                      {QStringLiteral("tool_use_id"), result.callId},
                      {QStringLiteral("content"), result.content}};
    if (result.error)
        block.insert(QStringLiteral("is_error"), true);
    return block;
}

} // namespace

QJsonObject ClaudeMessages::body(const AiRequest &request, const ClaudeSettings &settings)
{
    const QJsonObject thinking{
        {QStringLiteral("type"), QStringLiteral("adaptive")},
        {QStringLiteral("block_binding"), QJsonObject{{QStringLiteral("prefix_mismatch_behavior"), QStringLiteral("drop_block")}}}};
    return {{QStringLiteral("model"), settings.model},
            {QStringLiteral("max_tokens"), settings.maxTokens},
            {QStringLiteral("system"), QJsonArray{text(request.system)}},
            {QStringLiteral("tools"), request.tools},
            {QStringLiteral("messages"), messages(request.turns)},
            {QStringLiteral("thinking"), thinking},
            {QStringLiteral("output_config"), QJsonObject{{QStringLiteral("effort"), settings.effort}}},
            {QStringLiteral("cache_control"), QJsonObject{{QStringLiteral("type"), QStringLiteral("ephemeral")}}},
            {QStringLiteral("fallbacks"), QStringLiteral("default")}};
}

AiReply ClaudeMessages::reply(int status, const QByteArray &body)
{
    const QJsonObject json = QJsonDocument::fromJson(body).object();
    if (status != Ok)
        return AiReply::failure(httpError(status, json));
    if (json.isEmpty())
        return AiReply::failure(tr("a resposta veio num formato inesperado"));
    return success(json);
}

AiReply ClaudeMessages::networkFailure(bool timedOut)
{
    return AiReply::failure(timedOut ? tr("a resposta demorou demais") : tr("sem conexão com a internet"));
}

AiReply ClaudeMessages::missingKey()
{
    return AiReply::failure(tr("falta a chave de API da Anthropic (Configurações › Assistente)"));
}

QJsonArray ClaudeMessages::messages(const QList<AiTurn> &turns)
{
    QJsonArray messages;
    for (const AiTurn &turn : turns)
        messages.append(message(turn));
    return messages;
}

QJsonObject ClaudeMessages::message(const AiTurn &turn)
{
    QJsonArray content;
    switch (turn.role) {
    case AiTurn::Role::User:
        if (!turn.context.isEmpty())
            content.append(contextBlock(turn.context));
        content.append(text(turn.text));
        break;
    case AiTurn::Role::Assistant:
        if (!turn.raw.isEmpty())
            return {{QStringLiteral("role"), QStringLiteral("assistant")}, {QStringLiteral("content"), turn.raw}};
        if (!turn.text.isEmpty())
            content.append(text(turn.text));
        for (const AiToolCall &call : turn.calls)
            content.append(toolUse(call));
        return {{QStringLiteral("role"), QStringLiteral("assistant")}, {QStringLiteral("content"), content}};
    case AiTurn::Role::ToolResults:
        for (const AiToolResult &result : turn.results)
            content.append(toolResult(result));
        if (!turn.context.isEmpty())
            content.append(contextBlock(turn.context));
        break;
    }
    return {{QStringLiteral("role"), QStringLiteral("user")}, {QStringLiteral("content"), content}};
}

AiReply ClaudeMessages::success(const QJsonObject &json)
{
    const QString stop = json.value(QStringLiteral("stop_reason")).toString();
    if (stop == QLatin1String("refusal"))
        return AiReply::refusal();
    if (stop == QLatin1String("max_tokens"))
        return AiReply::failure(tr("a resposta ficou longa demais"));
    const QJsonArray content = json.value(QStringLiteral("content")).toArray();
    QStringList texts;
    QList<AiToolCall> calls;
    for (const QJsonValue &each : content) {
        const QJsonObject block = each.toObject();
        const QString type = block.value(QStringLiteral("type")).toString();
        if (type == QLatin1String("text"))
            texts.append(block.value(QStringLiteral("text")).toString());
        else if (type == QLatin1String("tool_use"))
            calls.append({block.value(QStringLiteral("id")).toString(), block.value(QStringLiteral("name")).toString(),
                          block.value(QStringLiteral("input")).toObject()});
    }
    return AiReply::answer(texts.join(QLatin1Char('\n')).trimmed(), calls, content);
}

QString ClaudeMessages::httpError(int status, const QJsonObject &json)
{
    const QString message = json.value(QStringLiteral("error")).toObject().value(QStringLiteral("message")).toString();
    switch (status) {
    case Unauthorized:
    case Forbidden: return tr("a chave de API não foi aceita");
    case TooManyRequests: return tr("o limite de uso foi atingido; tente de novo em instantes");
    case Overloaded: return tr("o serviço de IA está sobrecarregado; tente de novo em instantes");
    case BadRequest: return tr("a API recusou o pedido: %1").arg(message);
    default: break;
    }
    if (status >= ServerError)
        return tr("o serviço de IA está com problemas (erro %1)").arg(status);
    return tr("erro %1 da API").arg(status);
}

} // namespace fourclip

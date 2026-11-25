#include "ApiProtocol.h"

#include "ApiState.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonParseError>

namespace fourclip {

namespace {

const QString TypeKey = QStringLiteral("type");
const QString IdKey = QStringLiteral("id");
const QString HelloType = QStringLiteral("hello");
const QString PairType = QStringLiteral("pair");
const QString PermissionsKey = QStringLiteral("permissions");

QJsonObject withId(QJsonObject message, const QJsonValue &id)
{
    if (!id.isUndefined() && !id.isNull())
        message.insert(IdKey, id);
    return message;
}

// Só texto, número e booleano viram parâmetro. Objeto, lista e null são recusados: tratar como
// "sem valor" faria Cut&input={...} cortar o preview em vez de dar erro.
std::optional<QString> paramText(const QJsonValue &value)
{
    if (value.isString())
        return value.toString();
    if (value.isBool())
        return value.toBool() ? QStringLiteral("true") : QStringLiteral("false");
    if (value.isDouble())
        return QString::number(value.toDouble(), 'g', 15);
    return std::nullopt;
}

} // namespace

ApiProtocol::ApiProtocol(ApiFunctions *functions, const ApiState *state)
    : m_functions(functions)
    , m_state(state)
    , m_routes{
          {QStringLiteral("function"), {&ApiProtocol::runFunction, std::nullopt}},
          {QStringLiteral("state"), {&ApiProtocol::sendState, ApiPermission::Read}},
          {QStringLiteral("ping"), {&ApiProtocol::pong, std::nullopt}},
      }
{
    Q_ASSERT(functions && state);
}

QJsonObject ApiProtocol::reply(const QByteArray &message, ApiPermissions granted)
{
    QJsonParseError parseError;
    const QJsonDocument document = QJsonDocument::fromJson(message, &parseError);
    if (parseError.error != QJsonParseError::NoError || !document.isObject())
        return error({}, QStringLiteral("invalid_json"), tr("Mensagem não é um objeto JSON válido."));
    const QJsonObject object = document.object();
    const QString type = object.value(TypeKey).toString();
    const auto route = m_routes.constFind(type);
    if (route == m_routes.cend())
        return error(object.value(IdKey), QStringLiteral("unknown_type"),
                     tr("Tipo de mensagem desconhecido: %1").arg(type));
    if (route->permission && !granted.testFlag(*route->permission))
        return error(object.value(IdKey), ApiResult::ForbiddenCode,
                     tr("Este token não tem permissão para %1.").arg(type));
    return (this->*route->handler)(object, granted);
}

ApiProtocol::Greeting ApiProtocol::parseGreeting(const QByteArray &message)
{
    const QJsonObject object = QJsonDocument::fromJson(message).object();
    const QString type = object.value(TypeKey).toString();
    Greeting greeting;
    if (type == HelloType)
        greeting.kind = Greeting::Kind::Hello;
    else if (type == PairType)
        greeting.kind = Greeting::Kind::Pair;
    greeting.token = object.value(QStringLiteral("token")).toString();
    greeting.code = object.value(QStringLiteral("code")).toString();
    greeting.client = object.value(QStringLiteral("client")).toString().trimmed();
    greeting.id = object.value(IdKey);
    return greeting;
}

QJsonObject ApiProtocol::helloReply(const QJsonValue &id, ApiPermissions granted, const QJsonObject &identity)
{
    QJsonObject reply{{TypeKey, HelloType},
                      {QStringLiteral("ok"), true},
                      {QStringLiteral("server"), QStringLiteral("4clip")},
                      {QStringLiteral("protocol"), 1},
                      {PermissionsKey, QJsonArray::fromStringList(apiPermissionKeys(granted))}};
    for (auto it = identity.constBegin(); it != identity.constEnd(); ++it)
        reply.insert(it.key(), it.value());
    return withId(reply, id);
}

QJsonObject ApiProtocol::pairedReply(const QJsonValue &id, const QString &token, ApiPermissions permissions)
{
    return withId({{TypeKey, QStringLiteral("paired")},
                   {QStringLiteral("token"), token},
                   {PermissionsKey, QJsonArray::fromStringList(apiPermissionKeys(permissions))}},
                  id);
}

QJsonObject ApiProtocol::event(const QString &name, const QJsonObject &data)
{
    return {{TypeKey, QStringLiteral("event")}, {QStringLiteral("event"), name}, {QStringLiteral("data"), data}};
}

QJsonObject ApiProtocol::error(const QJsonValue &id, const QString &code, const QString &text)
{
    const QJsonObject message{
        {TypeKey, QStringLiteral("error")},
        {QStringLiteral("code"), code},
        {QStringLiteral("error"), text},
    };
    return withId(message, id);
}

std::optional<ApiParams> ApiProtocol::paramsFrom(const QJsonValue &params)
{
    if (params.isUndefined() || params.isNull())
        return ApiParams{};
    if (!params.isObject())
        return std::nullopt;
    const QJsonObject object = params.toObject();
    ApiParams result;
    for (auto it = object.constBegin(); it != object.constEnd(); ++it) {
        const std::optional<QString> text = paramText(it.value());
        if (!text)
            return std::nullopt;
        result.insert(it.key().toLower(), *text);
    }
    return result;
}

QJsonObject ApiProtocol::runFunction(const QJsonObject &message, ApiPermissions granted)
{
    const QString name = message.value(QStringLiteral("name")).toString();
    const std::optional<ApiParams> params = paramsFrom(message.value(QStringLiteral("params")));
    if (!params)
        return error(message.value(IdKey), QStringLiteral("invalid_params"),
                     tr("\"params\" tem que ser um objeto só com textos, números ou booleanos."));
    QJsonObject result = m_functions->execute(name, *params, granted).toJson();
    result.insert(TypeKey, QStringLiteral("result"));
    return withId(result, message.value(IdKey));
}

QJsonObject ApiProtocol::sendState(const QJsonObject &message, ApiPermissions)
{
    return withId({{TypeKey, QStringLiteral("state")}, {QStringLiteral("state"), m_state->state()}},
                  message.value(IdKey));
}

QJsonObject ApiProtocol::pong(const QJsonObject &message, ApiPermissions)
{
    return withId({{TypeKey, QStringLiteral("pong")}}, message.value(IdKey));
}

} // namespace fourclip

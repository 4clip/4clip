#pragma once

#include "ApiFunctions.h"

#include <QCoreApplication>
#include <QHash>
#include <QJsonObject>
#include <QJsonValue>

#include <optional>

namespace fourclip {

class ApiState;

// Mensagens JSON do WebSocket da API (sem rede: o servidor só transporta). Toda mensagem tem
// "type"; pedidos podem ter "id", que volta igual na resposta. Tipos novos (ex.: os de plugins
// externos, etapa 6) entram na tabela de handlers sem mudar o servidor. Protocolo em docs/API.md.
class ApiProtocol
{
    Q_DECLARE_TR_FUNCTIONS(ApiProtocol)

public:
    // Códigos de fechamento do WebSocket (4000–4999 são livres para a aplicação).
    static constexpr int CloseDisconnected = 4000; // o operador desconectou o cliente
    static constexpr int CloseUnauthorized = 4001; // sem hello válido, token errado ou trocado
    static constexpr int CloseServerFull = 4003;   // limite de clientes

    // Primeira mensagem de uma conexão: hello (com token) ou pair (com o código de pareamento).
    struct Greeting
    {
        enum class Kind { Other, Hello, Pair };
        Kind kind = Kind::Other;
        QString token; // hello (ainda precisa ser conferido)
        QString code;  // pair
        QString client;
        QJsonValue id;
    };

    ApiProtocol(ApiFunctions *functions, const ApiState *state);

    // Resposta a uma mensagem de um cliente já autenticado, com as permissões do token dele
    // agora. Nunca vazia.
    QJsonObject reply(const QByteArray &message, ApiPermissions granted);

    static Greeting parseGreeting(const QByteArray &message);
    // `identity`: {project, host, httpPort, wsPort} do ApiState (vão no hello junto do resto).
    static QJsonObject helloReply(const QJsonValue &id, ApiPermissions granted, const QJsonObject &identity = {});
    static QJsonObject pairedReply(const QJsonValue &id, const QString &token, ApiPermissions permissions);
    static QJsonObject event(const QString &name, const QJsonObject &data);
    // {type:"error", id?, code, error}. Códigos: invalid_json, unknown_type, invalid_params,
    // binary_not_supported, forbidden, invalid_code, code_expired, too_many_attempts,
    // pairing_failed.
    static QJsonObject error(const QJsonValue &id, const QString &code, const QString &text);

    // JSON → parâmetros de função: chaves em minúsculas, números e booleanos como texto. Ausente
    // é sem parâmetros; nullopt se não é objeto ou tem valor que não é texto, número ou booleano.
    static std::optional<ApiParams> paramsFrom(const QJsonValue &params);

private:
    using Handler = QJsonObject (ApiProtocol::*)(const QJsonObject &message, ApiPermissions granted);

    // Um tipo de mensagem e a permissão que ele exige (nullopt: qualquer token). "function"
    // não exige nada aqui: cada função tem a sua, no ApiFunctions.
    struct Route
    {
        Handler handler = nullptr;
        std::optional<ApiPermission> permission;
    };

    QJsonObject runFunction(const QJsonObject &message, ApiPermissions granted);
    QJsonObject sendState(const QJsonObject &message, ApiPermissions granted);
    QJsonObject pong(const QJsonObject &message, ApiPermissions granted);

    ApiFunctions *m_functions = nullptr;
    const ApiState *m_state = nullptr;
    QHash<QString, Route> m_routes;
};

} // namespace fourclip

#pragma once

#include "ApiFunctions.h"

#include <QCoreApplication>
#include <QHash>
#include <QJsonObject>
#include <QJsonValue>

#include <optional>

namespace take {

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

    struct Hello
    {
        bool valid = false; // é um hello (o token ainda precisa ser conferido)
        QString token;
        QString client;
        QJsonValue id;
    };

    ApiProtocol(ApiFunctions *functions, const ApiState *state);

    // Resposta a uma mensagem de um cliente já autenticado. Nunca vazia.
    QJsonObject reply(const QByteArray &message);

    static Hello parseHello(const QByteArray &message);
    static QJsonObject helloReply(const QJsonValue &id);
    static QJsonObject event(const QString &name, const QJsonObject &data);
    // {type:"error", id?, code, error}. Códigos: invalid_json, unknown_type, invalid_params,
    // binary_not_supported.
    static QJsonObject error(const QJsonValue &id, const QString &code, const QString &text);

    // JSON → parâmetros de função: chaves em minúsculas, números e booleanos como texto. Ausente
    // é sem parâmetros; nullopt se não é objeto ou tem valor que não é texto, número ou booleano.
    static std::optional<ApiParams> paramsFrom(const QJsonValue &params);

private:
    using Handler = QJsonObject (ApiProtocol::*)(const QJsonObject &message);

    QJsonObject runFunction(const QJsonObject &message);
    QJsonObject sendState(const QJsonObject &message);
    QJsonObject pong(const QJsonObject &message);

    ApiFunctions *m_functions = nullptr;
    const ApiState *m_state = nullptr;
    QHash<QString, Handler> m_handlers;
};

} // namespace take

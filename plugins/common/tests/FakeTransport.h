#pragma once

#include "ApiTransport.h"

#include <QHash>
#include <QJsonDocument>
#include <QJsonObject>
#include <QList>
#include <QPointer>
#include <QQueue>
#include <QTimer>

#include <utility>

namespace fourclip::plugincommon {

// Transporte de teste: respostas enfileiradas por rota ("GET /api/v1/hymnals"), entregues de
// forma assíncrona como na rede de verdade. Rota sem resposta enfileirada responde como
// "sem internet". Guarda os pedidos recebidos para os testes conferirem.
class FakeTransport : public ApiTransport
{
public:
    using Headers = QList<std::pair<QByteArray, QByteArray>>;

    void reply(const QString &route, int status, const QByteArray &body, const QByteArray &contentType = {},
               const Headers &headers = {})
    {
        m_replies[route].enqueue({status, body, contentType, {}, headers});
    }

    void replyJson(const QString &route, int status, const QJsonObject &body)
    {
        reply(route, status, QJsonDocument(body).toJson(QJsonDocument::Compact), QByteArrayLiteral("application/json"));
    }

    void replyOffline(const QString &route)
    {
        m_replies[route].enqueue({0, {}, {}, QStringLiteral("Host unreachable"), {}});
    }

    QList<ApiRequest> requests;

    QStringList routes() const
    {
        QStringList list;
        for (const ApiRequest &request : requests)
            list.append(routeOf(request));
        return list;
    }

    int pendingReplies() const
    {
        int count = 0;
        for (const auto &queue : m_replies)
            count += int(queue.size());
        return count;
    }

    void send(const ApiRequest &request, const QObject *context, TransportCallback done) override
    {
        requests.append(request);
        auto &queue = m_replies[routeOf(request)];
        const ApiResponse response = queue.isEmpty() ? ApiResponse{0, {}, {}, QStringLiteral("no route"), {}}
                                                     : queue.dequeue();
        const QPointer<const QObject> guard(context);
        QTimer::singleShot(0, [guard, response, done] {
            if (guard)
                done(response);
        });
    }

private:
    QHash<QString, QQueue<ApiResponse>> m_replies;
};

} // namespace fourclip::plugincommon

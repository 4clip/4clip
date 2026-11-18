#pragma once

#include "ApiTestRig.h"
#include "AudioModel.h"
#include "ObsWebSocketServer.h"
#include "ObsWsAuth.h"
#include "ObsWsCodes.h"

#include <QJsonArray>
#include <QSignalSpy>
#include <QWebSocket>

namespace take::test {

// A API de teste (ApiTestRig) mais o mixer do projeto de demonstração e o servidor obs-websocket
// na porta 0. Um por teste.
class ObsWsTestRig
{
public:
    static constexpr int WaitMs = ApiTestRig::WaitMs;

    ApiTestRig api;
    AudioModel *audio = new AudioModel(&api);
    ObsWebSocketServer *server = nullptr;

    ObsWsTestRig()
    {
        audio->setChannels(makeDemoProject().audioChannels);
        api.recording->update({{QStringLiteral("folder"), api.dir.path()}});
        server = new ObsWebSocketServer(
            {api.functions.get(), api.state, api.tokens, targets(), audio, nullptr, nullptr}, &api);
        server->listen(0);
    }

    ~ObsWsTestRig() { delete server; }

    ApiTargets targets() const { return {api.inputs, api.switcher, api.overlays, api.output, api.media}; }

    // Conecta e devolve o cliente; o Hello fica em `hello`.
    QWebSocket *connectClient(QJsonObject *hello = nullptr)
    {
        auto *client = new QWebSocket(QString(), QWebSocketProtocol::VersionLatest, &api);
        QSignalSpy received(client, &QWebSocket::textMessageReceived);
        client->open(QUrl(QStringLiteral("ws://127.0.0.1:%1").arg(server->port())));
        if (!received.wait(WaitMs))
            qWarning() << "obs-websocket não mandou o Hello" << client->errorString();
        if (hello && !received.isEmpty())
            *hello = ApiTestRig::parse(received.first().first().toString());
        return client;
    }

    // A resposta certa ao desafio do Hello.
    static QString authentication(const QJsonObject &hello, const QString &password)
    {
        const QJsonObject auth = hello.value(QStringLiteral("d")).toObject().value(QStringLiteral("authentication")).toObject();
        return QString::fromLatin1(ObsWsAuth::expected(password, auth.value(QStringLiteral("salt")).toString(),
                                                       auth.value(QStringLiteral("challenge")).toString()));
    }

    static QString identifyMessage(const QString &authentication, int subscriptions = ObsWs::EventSubscription::All)
    {
        return message(ObsWs::OpCode::Identify, {{QStringLiteral("rpcVersion"), 1},
                                                 {QStringLiteral("authentication"), authentication},
                                                 {QStringLiteral("eventSubscriptions"), subscriptions}});
    }

    // Conecta e se identifica com esta senha (o token principal se vazia).
    QWebSocket *identifiedClient(const QString &password = {}, int subscriptions = ObsWs::EventSubscription::All)
    {
        QJsonObject hello;
        QWebSocket *client = connectClient(&hello);
        const QString secret = password.isEmpty() ? api.token->value() : password;
        const QJsonObject reply = next(client, identifyMessage(authentication(hello, secret), subscriptions));
        if (reply.value(QStringLiteral("op")).toInt() != int(ObsWs::OpCode::Identified))
            qWarning() << "Identify recusado" << reply;
        return client;
    }

    static QString message(ObsWs::OpCode op, const QJsonObject &data)
    {
        return ApiTestRig::compact({{QStringLiteral("op"), int(op)}, {QStringLiteral("d"), data}});
    }

    static QString requestMessage(const QString &type, const QJsonObject &data = {}, const QString &id = QStringLiteral("r1"))
    {
        QJsonObject d{{QStringLiteral("requestType"), type}, {QStringLiteral("requestId"), id}};
        if (!data.isEmpty())
            d.insert(QStringLiteral("requestData"), data);
        return message(ObsWs::OpCode::Request, d);
    }

    // Manda e espera a próxima mensagem que não é evento.
    static QJsonObject next(QWebSocket *client, const QString &text)
    {
        QSignalSpy received(client, &QWebSocket::textMessageReceived);
        client->sendTextMessage(text);
        for (qsizetype i = 0;; ++i) {
            if (received.size() <= i && !received.wait(WaitMs))
                return {};
            const QJsonObject reply = ApiTestRig::parse(received.at(i).first().toString());
            if (reply.value(QStringLiteral("op")).toInt() != int(ObsWs::OpCode::Event))
                return reply;
        }
    }

    // O d da resposta de um pedido.
    static QJsonObject request(QWebSocket *client, const QString &type, const QJsonObject &data = {})
    {
        return next(client, requestMessage(type, data)).value(QStringLiteral("d")).toObject();
    }

    static int code(const QJsonObject &response)
    {
        return response.value(QStringLiteral("requestStatus")).toObject().value(QStringLiteral("code")).toInt();
    }
};

} // namespace take::test

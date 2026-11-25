#pragma once

#include "ApiFunctions.h"
#include "ApiPairing.h"
#include "ApiProtocol.h"
#include "ApiSnapshots.h"
#include "ApiState.h"
#include "ApiToken.h"
#include "ApiTokenRegistry.h"
#include "DemoProject.h"
#include "FakeEngine.h"
#include "HttpApiServer.h"
#include "InputModel.h"
#include "MediaController.h"
#include "MemorySecretStore.h"
#include "OutputController.h"
#include "OverlayController.h"
#include "PluginRegistry.h"
#include "RecordingController.h"
#include "StreamingController.h"
#include "SwitcherController.h"
#include "ThumbnailHost.h"
#include "TransitionsController.h"
#include "WebSocketApiServer.h"

#include <QJsonDocument>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QSettings>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QWebSocket>

#include <memory>

namespace fourclip::test {

// A API inteira por loopback (funções, tokens, pareamento, WebSocket e HTTP na porta 0), com o
// projeto de demonstração (program = 1, preview = 4) e um relógio que o teste controla.
// Um por teste: crie no init() e apague no cleanup().
class ApiTestRig : public QObject
{
public:
    static constexpr int WaitMs = 5000;

    QTemporaryDir dir;
    MemorySecretStore secrets;
    QDateTime now = QDateTime(QDate(2026, 11, 18), QTime(19, 0));
    FakeEngine *engine = new FakeEngine(this);
    InputModel *inputs = new InputModel(this);
    TransitionsController *transitions = new TransitionsController([](const QString &) { return true; }, this);
    SwitcherController *switcher = new SwitcherController(engine, inputs, transitions, this);
    OverlayController *overlays = new OverlayController(engine, inputs, this);
    StreamingController *streaming = new StreamingController(&secrets, keepChosenMix, this);
    RecordingController *recording = new RecordingController([] { return QStringLiteral("Evento"); }, {},
                                                             keepChosenMix, this);
    OutputController *output = new OutputController(engine, streaming, recording, this);
    MediaController *media = new MediaController(engine, inputs, this);
    // Miniaturas e snapshots: o motor falso só "gera" miniaturas com engine->thumbnails = true.
    ThumbnailHost *thumbnails = new ThumbnailHost(engine, this);
    qint64 nowMs = 0; // relógio dos snapshots
    ApiSnapshots *snapshots = new ApiSnapshots({thumbnails, inputs, [this] { return nowMs; }}, this);
    std::unique_ptr<QSettings> settings;
    // Plugins (PluginAction, funções do hinário, "hymnal" no state): vazio até o teste somar um.
    PluginRegistry *plugins = nullptr;
    std::unique_ptr<ApiToken> token;
    ApiTokenRegistry *tokens = nullptr;
    ApiPairing *pairing = nullptr;
    std::unique_ptr<ApiFunctions> functions;
    ApiState *state = nullptr;
    std::unique_ptr<ApiProtocol> protocol;
    WebSocketApiServer *webSocket = nullptr;
    HttpApiServer *http = nullptr;
    QNetworkAccessManager *network = new QNetworkAccessManager(this);

    ApiTestRig()
        : settings(std::make_unique<QSettings>(dir.filePath(QStringLiteral("fourclip.ini")), QSettings::IniFormat))
        , token(std::make_unique<ApiToken>(&secrets))
    {
        const Project demo = makeDemoProject();
        inputs->setInputs(demo.inputs);
        switcher->reset(demo.program, demo.preview);
        token->ensure();
        plugins = new PluginRegistry(settings.get(), pluginServices(), this);
        const ApiTargets targets = apiTargets();
        tokens = new ApiTokenRegistry({token.get(), settings.get(), &secrets, [this] { return now; }}, this);
        pairing = new ApiPairing({tokens, [this] { return now; }}, this);
        functions = std::make_unique<ApiFunctions>(targets);
        state = new ApiState(targets, this);
        protocol = std::make_unique<ApiProtocol>(functions.get(), state);
        webSocket = new WebSocketApiServer({protocol.get(), state, tokens, pairing}, this);
        http = new HttpApiServer({functions.get(), state, tokens, snapshots}, this);
        webSocket->listen(0);
        http->listen(0);
    }

    // Na ordem contrária à de criação: os servidores usam protocolo, funções e token, e os
    // controladores usam o motor.
    ~ApiTestRig() override
    {
        for (QObject *each : std::initializer_list<QObject *>{webSocket, http, network, state, pairing, tokens,
                                                              plugins, snapshots, thumbnails, media,
                                                              output, recording, streaming, overlays, switcher,
                                                              transitions, inputs, engine})
            delete each;
    }

    // Os controladores da API, com os botões de transição.
    ApiTargets apiTargets() const
    {
        ApiTargets targets{inputs, switcher, overlays, output, media};
        targets.transitions = transitions;
        targets.plugins = plugins;
        return targets;
    }

    PluginContext::Services pluginServices()
    {
        PluginContext::Services services;
        services.inputs = inputs;
        services.engine = engine;
        services.secrets = &secrets;
        services.storageRoot = dir.filePath(QStringLiteral("plugins"));
        services.isReservedStateKey = &ApiState::isReservedKey; // como no AppController
        return services;
    }

    QWebSocket *connectClient()
    {
        auto *client = new QWebSocket(QString(), QWebSocketProtocol::VersionLatest, this);
        QSignalSpy connected(client, &QWebSocket::connected);
        client->open(QUrl(QStringLiteral("ws://127.0.0.1:%1").arg(webSocket->port())));
        if (!connected.wait(WaitMs))
            qWarning() << "WebSocket não conectou" << client->errorString();
        return client;
    }

    // Manda e espera a resposta (eventos causados pelo pedido podem chegar antes dela).
    static QJsonObject exchange(QWebSocket *client, const QString &message)
    {
        QSignalSpy received(client, &QWebSocket::textMessageReceived);
        client->sendTextMessage(message);
        for (qsizetype next = 0;; ++next) {
            if (received.size() <= next && !received.wait(WaitMs))
                return {};
            const QJsonObject reply = parse(received.at(next).first().toString());
            if (reply.value(QStringLiteral("type")).toString() != QStringLiteral("event"))
                return reply;
        }
    }

    // Conecta e manda o hello com este token (o principal se vazio).
    QWebSocket *authenticatedClient(const QString &name = QStringLiteral("Teste"), const QString &secret = {})
    {
        QWebSocket *client = connectClient();
        const QJsonObject reply = exchange(client, hello(secret.isEmpty() ? token->value() : secret, name));
        if (!reply.value(QStringLiteral("ok")).toBool())
            qWarning() << "hello recusado" << reply;
        return client;
    }

    // Manda (se não é nulo) e espera o servidor fechar; -1 se não fechou.
    static int closeCodeAfter(QWebSocket *client, const QString &message)
    {
        QSignalSpy disconnected(client, &QWebSocket::disconnected);
        if (!message.isNull())
            client->sendTextMessage(message);
        if (!disconnected.wait(WaitMs))
            return -1;
        return int(client->closeCode());
    }

    static QString hello(const QString &secret, const QString &name)
    {
        return compact({{QStringLiteral("type"), QStringLiteral("hello")},
                        {QStringLiteral("token"), secret},
                        {QStringLiteral("client"), name}});
    }

    static QString pairMessage(const QString &code)
    {
        return compact({{QStringLiteral("type"), QStringLiteral("pair")},
                        {QStringLiteral("id"), QStringLiteral("p")},
                        {QStringLiteral("code"), code},
                        {QStringLiteral("client"), QStringLiteral("iPhone de Ana")}});
    }

    // Um código que com certeza não é o atual.
    QString wrongCode() const
    {
        return pairing->digits() == QStringLiteral("000000") ? QStringLiteral("000001") : QStringLiteral("000000");
    }

    QUrl httpUrl(const QString &pathAndQuery) const
    {
        return QUrl(QStringLiteral("http://127.0.0.1:%1%2").arg(http->port()).arg(pathAndQuery));
    }

    QNetworkReply *get(const QString &pathAndQuery, const QString &bearer = {})
    {
        QNetworkRequest request(httpUrl(pathAndQuery));
        if (!bearer.isEmpty())
            request.setRawHeader("Authorization", "Bearer " + bearer.toUtf8());
        QNetworkReply *reply = network->get(request);
        QSignalSpy finished(reply, &QNetworkReply::finished);
        finished.wait(WaitMs);
        return reply;
    }

    static int status(QNetworkReply *reply)
    {
        return reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
    }

    static QJsonObject parse(const QString &text) { return QJsonDocument::fromJson(text.toUtf8()).object(); }

    static QString compact(const QJsonObject &json)
    {
        return QString::fromUtf8(QJsonDocument(json).toJson(QJsonDocument::Compact));
    }
};

} // namespace fourclip::test

#include "ApiTestRig.h"

#include <QTest>

using namespace fourclip;
using namespace fourclip::test;

// O que o app mostra no topo: nome do preset aberto e do computador, e as portas, no hello e no
// state (WebSocket e HTTP); o evento "project" só quando o nome do preset muda.
class TestApiIdentity : public QObject
{
    Q_OBJECT

private:
    std::unique_ptr<ApiTestRig> rig;

    void setEndpoint()
    {
        rig->state->setEndpoint({QStringLiteral("192.168.0.10"), rig->webSocket->port(), 0, QStringLiteral("MacBook da mídia")});
    }

private slots:
    void init()
    {
        rig = std::make_unique<ApiTestRig>();
        rig->state->setProject(QStringLiteral("Evento de domingo"));
        setEndpoint();
    }
    void cleanup() { rig.reset(); }

    void helloCarriesProjectHostAndPorts()
    {
        QWebSocket *client = rig->connectClient();
        const QJsonObject hello = ApiTestRig::exchange(client, ApiTestRig::hello(rig->token->value(), QStringLiteral("iPhone")));
        QVERIFY(hello.value(QStringLiteral("ok")).toBool());
        QCOMPARE(hello.value(QStringLiteral("project")).toString(), QStringLiteral("Evento de domingo"));
        QCOMPARE(hello.value(QStringLiteral("host")).toString(), QStringLiteral("MacBook da mídia"));
        QCOMPARE(hello.value(QStringLiteral("wsPort")).toInt(), rig->webSocket->port());
        QVERIFY(hello.value(QStringLiteral("httpPort")).isNull()); // presente, e null: HTTP desligado
        QVERIFY(hello.contains(QStringLiteral("httpPort")));
        QCOMPARE(hello.value(QStringLiteral("protocol")).toInt(), 1);
    }

    // Sem leitura (um controlador físico), o hello é o de antes: nada de projeto, computador ou portas.
    void helloWithoutReadPermissionHasNoIdentity()
    {
        const QString inputsOnly = rig->tokens->issue(QStringLiteral("Controlador"), ApiPermission::Inputs);
        QWebSocket *client = rig->connectClient();
        const QJsonObject hello = ApiTestRig::exchange(client, ApiTestRig::hello(inputsOnly, QStringLiteral("Botões")));
        QVERIFY(hello.value(QStringLiteral("ok")).toBool());
        for (const char *key : {"project", "host", "httpPort", "wsPort"})
            QVERIFY2(!hello.contains(QString::fromLatin1(key)), key);
    }

    void stateCarriesTheSameOverWebSocketAndHttp()
    {
        rig->state->setEndpoint({QStringLiteral("192.168.0.10"), 4600, rig->http->port(), QStringLiteral("Sala")});
        QWebSocket *client = rig->authenticatedClient();
        const QJsonObject state = ApiTestRig::exchange(client, QStringLiteral(R"({"type":"state","id":"s"})"))
                                      .value(QStringLiteral("state")).toObject();
        QCOMPARE(state.value(QStringLiteral("project")).toString(), QStringLiteral("Evento de domingo"));
        QCOMPARE(state.value(QStringLiteral("host")).toString(), QStringLiteral("Sala"));
        QCOMPARE(state.value(QStringLiteral("wsPort")).toInt(), 4600);
        QCOMPARE(state.value(QStringLiteral("httpPort")).toInt(), rig->http->port());
        QVERIFY(state.contains(QStringLiteral("program"))); // o resto continua

        QNetworkReply *reply = rig->get(QStringLiteral("/api/v1/state"), rig->token->value());
        const QJsonObject http = ApiTestRig::parse(QString::fromUtf8(reply->readAll()));
        QCOMPARE(http.value(QStringLiteral("project")).toString(), QStringLiteral("Evento de domingo"));
        QCOMPARE(http.value(QStringLiteral("httpPort")).toInt(), rig->http->port());
    }

    void projectEventOnlyWhenTheNameChanges()
    {
        QWebSocket *client = rig->authenticatedClient();
        QSignalSpy received(client, &QWebSocket::textMessageReceived);
        rig->state->setProject(QStringLiteral("Evento de domingo")); // reabriu o mesmo: nada
        rig->state->setProject(QStringLiteral("Ensaio"));
        QVERIFY(received.wait(ApiTestRig::WaitMs));
        QCOMPARE(received.size(), 1);
        const QJsonObject event = ApiTestRig::parse(received.constFirst().first().toString());
        QCOMPARE(event.value(QStringLiteral("event")).toString(), QStringLiteral("project"));
        QCOMPARE(event.value(QStringLiteral("data")).toObject(), (QJsonObject{{QStringLiteral("project"), QStringLiteral("Ensaio")}}));
        QVERIFY(ApiState::eventNames().contains(QStringLiteral("project")));
    }

    // Abrir um preset (até com o mesmo nome) sempre avisa: os inputs podem ser outros.
    void openingAPresetAlwaysSendsProject()
    {
        QWebSocket *client = rig->authenticatedClient();
        QSignalSpy received(client, &QWebSocket::textMessageReceived);
        rig->state->projectOpened(QStringLiteral("Evento de domingo"));
        QVERIFY(received.wait(ApiTestRig::WaitMs));
        QCOMPARE(received.size(), 1);
        const QJsonObject event = ApiTestRig::parse(received.constFirst().first().toString());
        QCOMPARE(event.value(QStringLiteral("event")).toString(), QStringLiteral("project"));
        rig->state->setProject(QStringLiteral("Evento de domingo")); // o projectChanged que vem junto: nada
        QVERIFY(!received.wait(300));
    }

    void identityFieldsAreReservedForPlugins()
    {
        for (const char *key : {"project", "host", "httpPort", "wsPort", "program", "audio"})
            QVERIFY2(ApiState::isReservedKey(QString::fromLatin1(key)), key);
        QVERIFY(!ApiState::isReservedKey(QStringLiteral("hymnal")));
    }
};

QTEST_MAIN(TestApiIdentity)
#include "tst_apiidentity.moc"

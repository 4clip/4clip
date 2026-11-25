#include "MemorySecretStore.h"
#include "RtmpProbe.h"
#include "StreamConnectionTest.h"
#include "StreamingController.h"

#include <QSignalSpy>
#include <QTcpServer>
#include <QTcpSocket>
#include <QTest>

#include <memory>

using namespace fourclip;

namespace {

// Servidor só em 127.0.0.1, dentro do teste: responde como RTMP (S0+S1+S2), como HTTP, fecha
// depois do C0+C1 ou fica calado. Nada sai para a internet.
class LocalServer : public QObject
{
public:
    enum class Reply { Rtmp, Http, CloseAfterHello, Silent };

    explicit LocalServer(Reply reply)
        : m_reply(reply)
    {
        m_server.listen(QHostAddress::LocalHost, 0);
        connect(&m_server, &QTcpServer::newConnection, this, &LocalServer::accept);
    }

    quint16 port() const { return m_server.serverPort(); }
    QString url() const { return QStringLiteral("rtmp://127.0.0.1:%1/live").arg(port()); }

    int connections = 0;
    QByteArray received;

private:
    void accept()
    {
        while (QTcpSocket *socket = m_server.nextPendingConnection()) {
            ++connections;
            socket->setParent(this);
            connect(socket, &QTcpSocket::readyRead, this, [this, socket] { answer(socket); });
        }
    }

    void answer(QTcpSocket *socket)
    {
        const bool first = received.isEmpty();
        received += socket->readAll();
        if (m_reply == Reply::Http && first)
            socket->write("HTTP/1.1 400 Bad Request\r\n\r\n");
        else if (m_reply == Reply::CloseAfterHello && first)
            socket->close();
        else if (m_reply == Reply::Rtmp && !m_answered && received.size() >= 1 + RtmpProbe::HandshakeSize)
            sendHandshake(socket);
    }

    void sendHandshake(QTcpSocket *socket)
    {
        m_answered = true;
        QByteArray reply(1, RtmpProbe::RtmpVersion);
        reply += QByteArray(RtmpProbe::HandshakeSize, '\x01');      // S1
        reply += received.mid(1, RtmpProbe::HandshakeSize);         // S2: o C1 de volta
        socket->write(reply);
    }

    QTcpServer m_server;
    Reply m_reply;
    bool m_answered = false;
};

} // namespace

// "Testar conexão" do destino de transmissão: aperto de mão do RTMP contra servidores locais,
// falhas com o motivo certo, um teste por destino e resultado que cai quando o servidor muda.
class TestStreamConnectionTest : public QObject
{
    Q_OBJECT

private:
#ifdef Q_OS_WIN
    // No Windows a porta local fechada só é recusada depois das novas tentativas do TCP (~2 s, mais
    // no runner do CI com outros testes rodando juntos).
    static constexpr int ShortTimeoutMs = 10000;
#else
    static constexpr int ShortTimeoutMs = 1000;
#endif
    static constexpr int WaitMs = ShortTimeoutMs + 4000;

    std::unique_ptr<MemorySecretStore> secrets;
    StreamingController *streaming = nullptr;
    StreamConnectionTest *tester = nullptr;

    QString customDestination(const QString &server)
    {
        const QString id = streaming->addDestination(QStringLiteral("custom"));
        streaming->updateDestination(id, {{QStringLiteral("server"), server}});
        return id;
    }

    QString state(const QString &id) const
    {
        return tester->results().value(id).toMap().value(QStringLiteral("state")).toString();
    }
    QString message(const QString &id) const
    {
        return tester->results().value(id).toMap().value(QStringLiteral("message")).toString();
    }

private slots:
    void init()
    {
        secrets = std::make_unique<MemorySecretStore>();
        streaming = new StreamingController(secrets.get(), keepChosenMix, this);
        tester = new StreamConnectionTest(streaming, ShortTimeoutMs, this);
    }

    void cleanup()
    {
        delete tester;
        delete streaming;
        secrets.reset();
    }

    void rtmpServerAnswersOk()
    {
        LocalServer server(LocalServer::Reply::Rtmp);
        const QString id = customDestination(server.url());
        const QByteArray key = "chave-secreta-123";
        streaming->setKey(id, QString::fromLatin1(key));
        QSignalSpy changed(tester, &StreamConnectionTest::resultsChanged);
        tester->test(id);
        QCOMPARE(state(id), QStringLiteral("testing"));
        QVERIFY(tester->testing(id));
        QTRY_COMPARE_WITH_TIMEOUT(state(id), QStringLiteral("ok"), WaitMs);
        QVERIFY(message(id).contains(QStringLiteral(" ms")));
        QCOMPARE(changed.count(), 2); // testando, pronto
        // C0 + C1 e depois o C2 (o S1 de volta); a chave nunca vai.
        QTRY_VERIFY_WITH_TIMEOUT(server.received.size() >= 1 + 2 * RtmpProbe::HandshakeSize, WaitMs);
        QCOMPARE(server.received.at(0), RtmpProbe::RtmpVersion);
        QCOMPARE(server.received.mid(1 + RtmpProbe::HandshakeSize, RtmpProbe::HandshakeSize),
                 QByteArray(RtmpProbe::HandshakeSize, '\x01'));
        // Nada depois do C2 (nem connect nem publish), mesmo com uma chave guardada.
        QTest::qWait(100);
        QCOMPARE(server.received.size(), 1 + 2 * RtmpProbe::HandshakeSize);
        QVERIFY(!server.received.contains(key));
    }

    void closedPortIsRefused()
    {
        quint16 port = 0;
        {
            QTcpServer probe;
            QVERIFY(probe.listen(QHostAddress::LocalHost, 0));
            port = probe.serverPort();
        }
        const QString id = customDestination(QStringLiteral("rtmp://127.0.0.1:%1/live").arg(port));
        tester->test(id);
        QTRY_COMPARE_WITH_TIMEOUT(state(id), QStringLiteral("failed"), WaitMs);
        QVERIFY(message(id).contains(QStringLiteral("recusou")));
    }

    void httpServerIsNotRtmp()
    {
        LocalServer server(LocalServer::Reply::Http);
        const QString id = customDestination(server.url());
        tester->test(id);
        QTRY_COMPARE_WITH_TIMEOUT(state(id), QStringLiteral("failed"), WaitMs);
        QVERIFY(message(id).contains(QStringLiteral("não é um servidor RTMP")));
    }

    void serverThatHangsUpIsNotRtmp()
    {
        LocalServer server(LocalServer::Reply::CloseAfterHello);
        const QString id = customDestination(server.url());
        tester->test(id);
        QTRY_COMPARE_WITH_TIMEOUT(state(id), QStringLiteral("failed"), WaitMs);
        QVERIFY(message(id).contains(QStringLiteral("não é um servidor RTMP")));
    }

    void silentServerTimesOut()
    {
        LocalServer server(LocalServer::Reply::Silent);
        const QString id = customDestination(server.url());
        tester->test(id);
        QTRY_COMPARE_WITH_TIMEOUT(state(id), QStringLiteral("failed"), WaitMs);
        QCOMPARE(message(id), QStringLiteral("O servidor não respondeu em %1 s.").arg(ShortTimeoutMs / 1000));
    }

    void invalidAddressFailsAtOnce()
    {
        const QString id = customDestination(QStringLiteral("http://exemplo.com/live"));
        tester->test(id);
        QCOMPARE(state(id), QStringLiteral("failed"));
        QVERIFY(message(id).contains(QStringLiteral("rtmp://")));
        QVERIFY(!tester->testing(id));
    }

    void secondRequestWhileTestingIsIgnored()
    {
        LocalServer server(LocalServer::Reply::Silent);
        const QString id = customDestination(server.url());
        tester->test(id);
        tester->test(id);
        QTRY_COMPARE_WITH_TIMEOUT(server.connections, 1, WaitMs);
        QTest::qWait(100);
        QCOMPARE(server.connections, 1);
    }

    void unknownDestinationIsIgnored()
    {
        tester->test(QStringLiteral("nao-existe"));
        QVERIFY(tester->results().isEmpty());
    }

    void changingTheServerDropsTheResult()
    {
        LocalServer server(LocalServer::Reply::Rtmp);
        const QString id = customDestination(server.url());
        tester->test(id);
        QTRY_COMPARE_WITH_TIMEOUT(state(id), QStringLiteral("ok"), WaitMs);
        streaming->updateDestination(id, {{QStringLiteral("quality"), QStringLiteral("economy")}});
        QCOMPARE(state(id), QStringLiteral("ok")); // outro campo: o teste continua valendo
        streaming->updateDestination(id, {{QStringLiteral("server"), QStringLiteral("rtmp://outro.exemplo/live")}});
        QVERIFY(!tester->results().contains(id));
    }

    void removingTheDestinationStopsTheTest()
    {
        LocalServer server(LocalServer::Reply::Silent);
        const QString id = customDestination(server.url());
        tester->test(id);
        streaming->removeDestination(id);
        QVERIFY(tester->results().isEmpty());
        QTest::qWait(ShortTimeoutMs + 200);
        QVERIFY(tester->results().isEmpty()); // o tempo esgotado do teste parado não volta
    }

    void languageChangeRereadsMessages()
    {
        QSignalSpy changed(tester, &StreamConnectionTest::resultsChanged);
        tester->retranslate();
        QCOMPARE(changed.count(), 1);
    }
};

QTEST_MAIN(TestStreamConnectionTest)
#include "tst_streamconnectiontest.moc"

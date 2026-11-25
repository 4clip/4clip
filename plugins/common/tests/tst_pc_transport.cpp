#include "NetworkTransport.h"

#include <QHostAddress>
#include <QObject>
#include <QTcpServer>
#include <QTcpSocket>
#include <QTest>

#include <optional>

using namespace fourclip::plugincommon;

namespace {

// Servidor HTTP mínimo em 127.0.0.1: guarda o cabeçalho do pedido e responde 200 com ETag e
// X-Content-SHA256, como o pacote da Bíblia do servidor.
class TestHttpServer : public QObject
{
public:
    TestHttpServer()
    {
        connect(&m_server, &QTcpServer::newConnection, this, &TestHttpServer::accept);
        m_server.listen(QHostAddress::LocalHost, 0);
    }

    quint16 port() const { return m_server.serverPort(); }
    QByteArray request; // linha do pedido e cabeçalhos, como chegaram

private:
    void accept()
    {
        while (QTcpSocket *socket = m_server.nextPendingConnection()) {
            connect(socket, &QTcpSocket::readyRead, this, [this, socket] { read(socket); });
            connect(socket, &QTcpSocket::disconnected, socket, &QObject::deleteLater);
        }
    }

    void read(QTcpSocket *socket)
    {
        m_buffer += socket->readAll();
        if (!m_buffer.contains("\r\n\r\n"))
            return;
        request = m_buffer;
        const QByteArray body = "{}";
        socket->write("HTTP/1.1 200 OK\r\nContent-Type: application/json\r\nX-Content-SHA256: abc\r\n"
                      "ETag: \"x\"\r\nContent-Length: "
                      + QByteArray::number(body.size()) + "\r\nConnection: close\r\n\r\n" + body);
        socket->disconnectFromHost();
    }

    QTcpServer m_server;
    QByteArray m_buffer;
};

QByteArray headerLine(const QByteArray &request, const QByteArray &name)
{
    for (const QByteArray &line : request.split('\n')) {
        const QByteArray trimmed = line.trimmed();
        if (trimmed.toLower().startsWith(name.toLower() + ':'))
            return trimmed.mid(name.size() + 1).trimmed();
    }
    return {};
}

} // namespace

class TransportTest : public QObject
{
    Q_OBJECT

private:
    static std::optional<ApiResponse> fetch(const NetworkTransport::Options &options, const ApiRequest &request)
    {
        NetworkTransport transport(options);
        std::optional<ApiResponse> received;
        QObject context;
        transport.send(request, &context, [&received](const ApiResponse &response) { received = response; });
        const bool arrived = QTest::qWaitFor([&received] { return received.has_value(); }, 5000);
        return arrived ? received : std::nullopt;
    }

    static NetworkTransport::Options optionsFor(const TestHttpServer &server, const QString &path = {})
    {
        NetworkTransport::Options options;
        options.baseUrl = QUrl(QStringLiteral("http://127.0.0.1:%1%2").arg(server.port()).arg(path));
        options.product = QStringLiteral("TestePlugin");
        options.appVersion = QStringLiteral("9.9");
        return options;
    }

private slots:
    void readsResponseHeadersIgnoringCase()
    {
        TestHttpServer server;
        QVERIFY(server.port() > 0);
        ApiRequest request;
        request.path = QStringLiteral("/api/v1/bible/versions");
        const auto response = fetch(optionsFor(server), request);

        QVERIFY(response.has_value());
        QCOMPARE(response->status, 200);
        QCOMPARE(response->header("x-content-sha256"), QByteArray("abc"));
        QCOMPARE(response->header("ETAG"), QByteArray("\"x\""));
        QVERIFY(response->header("X-Nao-Veio").isEmpty());
    }

    void sendsProductInUserAgent()
    {
        TestHttpServer server;
        ApiRequest request;
        request.path = QStringLiteral("/api/v1/bible/versions");
        QVERIFY(fetch(optionsFor(server), request).has_value());

        QCOMPARE(headerLine(server.request, "User-Agent"), QByteArray("4clip/9.9 TestePlugin"));
    }

    void buildsUrlFromBaseAndPath()
    {
        TestHttpServer server;
        ApiRequest request;
        request.path = QStringLiteral("/api/v1/bible/versions/porbrbsl/chapters/1");
        request.query.addQueryItem(QStringLiteral("start"), QStringLiteral("2"));
        QVERIFY(fetch(optionsFor(server), request).has_value());

        QVERIFY2(server.request.startsWith("GET /api/v1/bible/versions/porbrbsl/chapters/1?start=2 HTTP/1.1"),
                 server.request.constData());
    }

    void keepsBasePathWithTrailingSlash()
    {
        TestHttpServer server;
        ApiRequest request;
        request.path = QStringLiteral("/api/v1/bible/versions");
        QVERIFY(fetch(optionsFor(server, QStringLiteral("/raiz/")), request).has_value());

        QVERIFY2(server.request.startsWith("GET /raiz/api/v1/bible/versions HTTP/1.1"), server.request.constData());
    }
};

QTEST_MAIN(TransportTest)
#include "tst_pc_transport.moc"

#pragma once

#include <QHash>
#include <QHostAddress>
#include <QList>
#include <QTcpServer>
#include <QTcpSocket>
#include <QUrl>

#include <memory>

namespace fourclip::test {

// API Messages falsa em 127.0.0.1 (porta livre): guarda cada pedido e responde com o que o
// teste mandar. `silent` não responde (para o tempo limite).
class FakeClaudeServer
{
public:
    struct Request
    {
        QHash<QByteArray, QByteArray> headers; // nomes em minúsculas
        QByteArray body;
    };

    QList<Request> requests;
    int status = 200;
    QByteArray response = R"({"stop_reason":"end_turn","content":[{"type":"text","text":"Pronto."}]})";
    bool silent = false;

    FakeClaudeServer()
    {
        QObject::connect(&m_server, &QTcpServer::newConnection, &m_server, [this] {
            while (QTcpSocket *socket = m_server.nextPendingConnection())
                accept(socket);
        });
        m_server.listen(QHostAddress::LocalHost, 0);
    }

    QUrl endpoint() const { return QUrl(QStringLiteral("http://127.0.0.1:%1/v1/messages").arg(m_server.serverPort())); }

private:
    void accept(QTcpSocket *socket)
    {
        auto buffer = std::make_shared<QByteArray>();
        QObject::connect(socket, &QTcpSocket::disconnected, socket, &QObject::deleteLater);
        QObject::connect(socket, &QTcpSocket::readyRead, socket, [this, socket, buffer] {
            buffer->append(socket->readAll());
            Request request;
            if (!parse(*buffer, request))
                return;
            buffer->clear();
            requests.append(request);
            if (silent)
                return;
            QByteArray reply = "HTTP/1.1 " + QByteArray::number(status) + " Status\r\nContent-Type: application/json\r\n";
            reply += "Content-Length: " + QByteArray::number(response.size()) + "\r\nConnection: close\r\n\r\n";
            socket->write(reply + response);
            socket->disconnectFromHost();
        });
    }

    static bool parse(const QByteArray &data, Request &request)
    {
        const qsizetype end = data.indexOf("\r\n\r\n");
        if (end < 0)
            return false;
        const QList<QByteArray> lines = data.left(end).split('\n');
        for (qsizetype i = 1; i < lines.size(); ++i) {
            const qsizetype colon = lines.at(i).indexOf(':');
            if (colon > 0)
                request.headers.insert(lines.at(i).left(colon).trimmed().toLower(), lines.at(i).mid(colon + 1).trimmed());
        }
        const qsizetype length = request.headers.value("content-length").toLongLong();
        if (data.size() < end + 4 + length)
            return false;
        request.body = data.mid(end + 4, length);
        return true;
    }

    QTcpServer m_server;
};

} // namespace fourclip::test

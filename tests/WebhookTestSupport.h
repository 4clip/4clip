#pragma once

#include "WebhookScheduler.h"

#include <QHash>
#include <QHostAddress>
#include <QList>
#include <QPointer>
#include <QTcpServer>
#include <QTcpSocket>
#include <QUrl>

#include <functional>
#include <memory>
#include <utility>

namespace fourclip::test {

// Agenda dos webhooks sem esperar de verdade: guarda as tarefas e o teste as roda.
class FakeWebhookScheduler final : public WebhookScheduler
{
public:
    struct Task
    {
        int delayMs = 0;
        QPointer<QObject> context;
        std::function<void()> run;
    };

    QDateTime current {QDate(2026, 11, 15), QTime(10, 0)};
    QList<Task> tasks;

    QDateTime now() const override { return current; }
    void schedule(int delayMs, QObject *context, std::function<void()> task) override
    {
        tasks.append({delayMs, context, std::move(task)});
    }
    // Avança o relógio até a próxima tarefa e a roda. Devolve o atraso dela (-1 sem tarefa).
    int runNext()
    {
        if (tasks.isEmpty())
            return -1;
        Task task = tasks.takeFirst();
        current = current.addMSecs(task.delayMs);
        if (task.context)
            task.run();
        return task.delayMs;
    }
};

// Servidor HTTP mínimo em 127.0.0.1, porta livre. Responde `status` com `body`, ou não
// responde nada (`hang`; release() responde depois), ou redireciona para `redirectTo`.
class LocalHttpServer
{
public:
    struct Request
    {
        QByteArray method;
        QByteArray path;
        QHash<QByteArray, QByteArray> headers; // nomes em minúsculas
        QByteArray body;
    };

    int status = 200;
    QByteArray body = QByteArrayLiteral("ok");
    bool hang = false;
    QUrl redirectTo;
    QHash<QByteArray, int> statusFor; // por caminho; os outros recebem `status`
    QList<Request> requests;

    LocalHttpServer()
    {
        QObject::connect(&m_server, &QTcpServer::newConnection, &m_server, [this] {
            while (QTcpSocket *socket = m_server.nextPendingConnection())
                accept(socket);
        });
        m_server.listen(QHostAddress::LocalHost, 0);
    }

    bool isListening() const { return m_server.isListening(); }
    QString url(const QString &path = QStringLiteral("/hook")) const
    {
        return QStringLiteral("http://127.0.0.1:%1%2").arg(m_server.serverPort()).arg(path);
    }
    quint16 port() const { return m_server.serverPort(); }

    // Responde agora (com `status` e `body` atuais) os pedidos que ficaram sem resposta em `hang`.
    void release()
    {
        const QList<QPointer<QTcpSocket>> held = std::exchange(m_held, {});
        for (const QPointer<QTcpSocket> &socket : held) {
            if (socket)
                write(socket, status);
        }
    }

private:
    void accept(QTcpSocket *socket)
    {
        auto buffer = std::make_shared<QByteArray>();
        QObject::connect(socket, &QTcpSocket::disconnected, socket, &QObject::deleteLater);
        QObject::connect(socket, &QTcpSocket::readyRead, socket, [this, socket, buffer] {
            buffer->append(socket->readAll());
            Request request;
            if (parse(*buffer, request)) {
                buffer->clear();
                requests.append(request);
                reply(socket, request.path);
            }
        });
    }

    static bool parse(const QByteArray &data, Request &request)
    {
        const qsizetype end = data.indexOf("\r\n\r\n");
        if (end < 0)
            return false;
        const QList<QByteArray> lines = data.left(end).split('\n');
        const QList<QByteArray> first = lines.value(0).trimmed().split(' ');
        request.method = first.value(0);
        request.path = first.value(1);
        for (qsizetype i = 1; i < lines.size(); ++i) {
            const qsizetype colon = lines.at(i).indexOf(':');
            if (colon > 0)
                request.headers.insert(
                    lines.at(i).left(colon).trimmed().toLower(), lines.at(i).mid(colon + 1).trimmed());
        }
        const qsizetype length = request.headers.value("content-length").toLongLong();
        if (data.size() < end + 4 + length)
            return false;
        request.body = data.mid(end + 4, length);
        return true;
    }

    void reply(QTcpSocket *socket, const QByteArray &path)
    {
        if (hang)
            m_held.append(socket);
        else
            write(socket, statusFor.value(path, status));
    }

    void write(QTcpSocket *socket, int code)
    {
        QByteArray response = "HTTP/1.1 " + QByteArray::number(code) + " Status\r\n";
        if (!redirectTo.isEmpty())
            response += "Location: " + redirectTo.toEncoded() + "\r\n";
        response += "Content-Length: " + QByteArray::number(body.size()) + "\r\nConnection: close\r\n\r\n" + body;
        socket->write(response);
        socket->disconnectFromHost();
    }

    QTcpServer m_server;
    QList<QPointer<QTcpSocket>> m_held;
};

} // namespace fourclip::test

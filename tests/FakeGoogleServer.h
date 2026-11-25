#pragma once

#include "GoogleApp.h"

#include <QCryptographicHash>
#include <QHash>
#include <QHostAddress>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSet>
#include <QTcpServer>
#include <QTcpSocket>
#include <QUrl>
#include <QUrlQuery>

#include <algorithm>
#include <memory>

namespace fourclip::test {

// Google falso em 127.0.0.1 (porta livre): OAuth (consentimento simulado, troca do code com o
// PKCE conferido, renovação, revogação) e o Drive (envio resumable com 308/Range, metadados com
// md5Checksum, pastas). Os pedidos ao Drive só passam com um access token que ele emitiu.
class FakeGoogleServer
{
public:
    struct Request
    {
        QByteArray method;
        QString path;
        QUrlQuery query;
        QHash<QByteArray, QByteArray> headers; // nomes em minúsculas
        QByteArray body;
    };
    struct Session
    {
        QString name;
        QString parent;
        qint64 total = 0;
        QByteArray data;
    };
    struct File
    {
        QString name;
        QString parent;
        QString mimeType;
        QByteArray data;
        bool trashed = false;
    };

    static constexpr qint64 Alignment = 256 * 1024;

    QString clientId = QStringLiteral("cliente-teste.apps.googleusercontent.com");
    QString clientSecret = QStringLiteral("segredo-do-app");
    QString refreshToken = QStringLiteral("refresh-1");

    QList<Request> requests;
    QSet<QString> validTokens;
    QHash<QString, Session> sessions;
    QHash<QString, File> files;
    QStringList revoked;
    int pkceChecks = 0;     // trocas de code com o code_verifier conferido
    int refreshes = 0;
    int dropChunk = 0;      // número do pedaço (1, 2…) que guarda só 256 KiB e cai sem resposta
    bool corruptMd5 = false;

    FakeGoogleServer()
    {
        QObject::connect(&m_server, &QTcpServer::newConnection, &m_server, [this] {
            while (QTcpSocket *socket = m_server.nextPendingConnection())
                accept(socket);
        });
        m_server.listen(QHostAddress::LocalHost, 0);
    }

    bool isListening() const { return m_server.isListening(); }
    QString base() const { return QStringLiteral("http://127.0.0.1:%1").arg(m_server.serverPort()); }
    GoogleEndpoints endpoints() const
    {
        return {QUrl(base() + QStringLiteral("/o/oauth2/auth")), QUrl(base() + QStringLiteral("/token")),
            QUrl(base() + QStringLiteral("/revoke")), QUrl(base() + QStringLiteral("/drive/v3")),
            QUrl(base() + QStringLiteral("/upload/drive/v3"))};
    }
    GoogleAppCredentials credentials() const { return {clientId, clientSecret}; }

    // O "navegador": confere o pedido de autorização e devolve o endereço de retorno com o code.
    // Vazio se o pedido não está como o Google exige (PKCE S256, escopo, retorno local).
    QUrl authorize(const QUrl &authorizationUrl)
    {
        const QUrlQuery query(authorizationUrl);
        const QUrl redirect(query.queryItemValue(QStringLiteral("redirect_uri"), QUrl::FullyDecoded));
        const bool valid = query.queryItemValue(QStringLiteral("client_id")) == clientId
            && query.queryItemValue(QStringLiteral("response_type")) == u"code"
            && query.queryItemValue(QStringLiteral("code_challenge_method")) == u"S256"
            && query.queryItemValue(QStringLiteral("scope"), QUrl::FullyDecoded) == u"https://www.googleapis.com/auth/drive.file"
            && query.queryItemValue(QStringLiteral("access_type")) == u"offline"
            && redirect.host() == u"127.0.0.1" && !query.queryItemValue(QStringLiteral("code_challenge")).isEmpty();
        if (!valid)
            return {};
        m_code = QStringLiteral("code-%1").arg(++m_counter);
        m_challenge = query.queryItemValue(QStringLiteral("code_challenge")).toLatin1();
        m_redirect = redirect.toString();
        QUrl back = redirect;
        back.setQuery({{QStringLiteral("code"), m_code}, {QStringLiteral("state"), query.queryItemValue(QStringLiteral("state"))}});
        return back;
    }

    QList<Request> requestsTo(const QString &pathPrefix, const QByteArray &method = {}) const
    {
        QList<Request> found;
        for (const Request &request : requests) {
            if (request.path.startsWith(pathPrefix) && (method.isEmpty() || request.method == method))
                found.append(request);
        }
        return found;
    }
    QString addFolder(const QString &name)
    {
        const QString id = QStringLiteral("pasta-%1").arg(++m_counter);
        files.insert(id, {name, {}, QStringLiteral("application/vnd.google-apps.folder"), {}, false});
        return id;
    }
    QList<File> filesIn(const QString &parent) const
    {
        QList<File> found;
        for (const File &file : files) {
            if (file.parent == parent)
                found.append(file);
        }
        return found;
    }

private:
    struct Reply
    {
        int status = 200;
        QByteArray body;
        QList<QPair<QByteArray, QByteArray>> headers;
        bool drop = false;
    };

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
            const Reply reply = route(request);
            if (reply.drop)
                return socket->abort(); // o QNetworkAccessManager reenvia uma vez: chega com o offset velho
            write(socket, reply);
        });
    }

    static bool parse(const QByteArray &data, Request &request)
    {
        const qsizetype end = data.indexOf("\r\n\r\n");
        if (end < 0)
            return false;
        const QList<QByteArray> lines = data.left(end).split('\n');
        const QList<QByteArray> first = lines.value(0).trimmed().split(' ');
        for (qsizetype i = 1; i < lines.size(); ++i) {
            const qsizetype colon = lines.at(i).indexOf(':');
            if (colon > 0)
                request.headers.insert(lines.at(i).left(colon).trimmed().toLower(), lines.at(i).mid(colon + 1).trimmed());
        }
        const qsizetype length = request.headers.value("content-length").toLongLong();
        if (data.size() < end + 4 + length)
            return false;
        request.method = first.value(0);
        const QUrl url = QUrl::fromEncoded("http://local" + first.value(1));
        request.path = url.path();
        request.query = QUrlQuery(url);
        request.body = data.mid(end + 4, length);
        return true;
    }

    Reply route(const Request &request)
    {
        if (request.path == u"/token")
            return token(QUrlQuery(QString::fromUtf8(request.body)));
        if (request.path == u"/revoke") {
            revoked.append(QUrlQuery(QString::fromUtf8(request.body)).queryItemValue(QStringLiteral("token")));
            return {200, "{}", {}, false};
        }
        const QByteArray bearer = request.headers.value("authorization");
        if (!bearer.startsWith("Bearer ") || !validTokens.contains(QString::fromUtf8(bearer.mid(7))))
            return {401, error(401, "authError"), {}, false};
        if (request.path == u"/upload/drive/v3/files" && request.method == "POST")
            return openSession(request);
        if (request.path.startsWith(u"/upload/session/"))
            return sessionRequest(request, request.path.mid(16));
        if (request.path == u"/drive/v3/files")
            return request.method == "POST" ? createFolder(request) : listFolders();
        if (request.path.startsWith(u"/drive/v3/files/"))
            return fileRequest(request, QUrl::fromPercentEncoding(request.path.mid(16).toUtf8()));
        return {404, error(404, "notFound"), {}, false};
    }

    Reply token(const QUrlQuery &form)
    {
        if (form.queryItemValue(QStringLiteral("client_id")) != clientId
            || form.queryItemValue(QStringLiteral("client_secret")) != clientSecret)
            return {401, R"({"error":"invalid_client"})", {}, false};
        const QString grant = form.queryItemValue(QStringLiteral("grant_type"));
        if (grant == u"authorization_code")
            return exchangeCode(form);
        if (grant == u"refresh_token" && form.queryItemValue(QStringLiteral("refresh_token")) == refreshToken
            && !revoked.contains(refreshToken)) {
            ++refreshes;
            return issue(false);
        }
        return {400, R"({"error":"invalid_grant","error_description":"Token has been expired or revoked."})", {}, false};
    }

    Reply exchangeCode(const QUrlQuery &form)
    {
        const QByteArray verifier = form.queryItemValue(QStringLiteral("code_verifier")).toLatin1();
        const QByteArray challenge = QCryptographicHash::hash(verifier, QCryptographicHash::Sha256)
                                         .toBase64(QByteArray::Base64UrlEncoding | QByteArray::OmitTrailingEquals);
        const bool valid = !m_code.isEmpty() && form.queryItemValue(QStringLiteral("code")) == m_code
            && challenge == m_challenge && form.queryItemValue(QStringLiteral("redirect_uri"), QUrl::FullyDecoded) == m_redirect;
        m_code.clear();
        if (!valid)
            return {400, R"({"error":"invalid_grant"})", {}, false};
        ++pkceChecks;
        return issue(true);
    }

    Reply issue(bool withRefreshToken)
    {
        const QString access = QStringLiteral("acesso-%1").arg(++m_counter);
        validTokens.insert(access);
        QJsonObject json {{QStringLiteral("access_token"), access}, {QStringLiteral("expires_in"), 3600},
            {QStringLiteral("token_type"), QStringLiteral("Bearer")},
            {QStringLiteral("scope"), QStringLiteral("https://www.googleapis.com/auth/drive.file")}};
        if (withRefreshToken)
            json.insert(QStringLiteral("refresh_token"), refreshToken);
        return {200, QJsonDocument(json).toJson(QJsonDocument::Compact), {{"Content-Type", "application/json"}}, false};
    }

    Reply openSession(const Request &request)
    {
        const QJsonObject metadata = QJsonDocument::fromJson(request.body).object();
        const QString parent = metadata.value(QStringLiteral("parents")).toArray().first().toString();
        if (!files.contains(parent))
            return {404, error(404, "notFound"), {}, false};
        const QString id = QStringLiteral("sessao-%1").arg(++m_counter);
        sessions.insert(id, {metadata.value(QStringLiteral("name")).toString(), parent,
                                request.headers.value("x-upload-content-length").toLongLong(), {}});
        return {200, {}, {{"Location", (base() + QStringLiteral("/upload/session/") + id).toUtf8()}}, false};
    }

    Reply sessionRequest(const Request &request, const QString &id)
    {
        if (!sessions.contains(id))
            return {404, error(404, "notFound"), {}, false};
        if (request.method == "DELETE") {
            sessions.remove(id);
            return {499, {}, {}, false};
        }
        Session &session = sessions[id];
        const QByteArray range = request.headers.value("content-range");
        if (range.startsWith("bytes */"))
            return progress(id, session);
        const QList<QByteArray> bounds = range.mid(6, range.indexOf('/') - 6).split('-');
        const qint64 first = bounds.value(0).toLongLong();
        const qint64 last = bounds.value(1).toLongLong();
        const bool isLast = last + 1 == session.total;
        if (first != session.data.size() || last - first + 1 != request.body.size() || (!isLast && request.body.size() % Alignment))
            return {400, error(400, "badRange"), {}, false};
        if (++m_chunkCount == dropChunk) {
            session.data += request.body.left(Alignment);
            return {0, {}, {}, true};
        }
        session.data += request.body;
        return progress(id, session);
    }

    Reply progress(const QString &id, Session &session)
    {
        if (session.data.size() < session.total) {
            QList<QPair<QByteArray, QByteArray>> headers;
            if (!session.data.isEmpty())
                headers.append({"Range", "bytes=0-" + QByteArray::number(session.data.size() - 1)});
            return {308, {}, headers, false};
        }
        const QString fileId = QStringLiteral("arquivo-%1").arg(++m_counter);
        files.insert(fileId, {session.name, session.parent, QStringLiteral("video/mp4"), session.data, false});
        sessions.remove(id);
        return json(QJsonObject {{QStringLiteral("id"), fileId}});
    }

    Reply fileRequest(const Request &request, const QString &id)
    {
        if (!files.contains(id))
            return {404, error(404, "notFound"), {}, false};
        if (request.method == "DELETE") {
            files.remove(id);
            return {204, {}, {}, false};
        }
        const File &file = files.value(id);
        QByteArray md5 = QCryptographicHash::hash(file.data, QCryptographicHash::Md5).toHex();
        if (corruptMd5)
            md5 = QByteArray(32, '0');
        return json(QJsonObject {{QStringLiteral("id"), id}, {QStringLiteral("name"), file.name},
            {QStringLiteral("size"), QString::number(file.data.size())}, {QStringLiteral("md5Checksum"), QString::fromLatin1(md5)},
            {QStringLiteral("webViewLink"), QStringLiteral("https://drive.example/file/d/%1/view").arg(id)},
            {QStringLiteral("trashed"), file.trashed}});
    }

    Reply listFolders() const
    {
        QJsonArray folders;
        for (auto it = files.cbegin(); it != files.cend(); ++it) {
            if (it->mimeType == u"application/vnd.google-apps.folder" && !it->trashed)
                folders.append(QJsonObject {{QStringLiteral("id"), it.key()}, {QStringLiteral("name"), it->name}});
        }
        return json(QJsonObject {{QStringLiteral("files"), folders}});
    }

    Reply createFolder(const Request &request)
    {
        const QJsonObject metadata = QJsonDocument::fromJson(request.body).object();
        const QString id = addFolder(metadata.value(QStringLiteral("name")).toString());
        return json(QJsonObject {{QStringLiteral("id"), id}, {QStringLiteral("name"), files.value(id).name}});
    }

    static Reply json(const QJsonObject &object)
    {
        return {200, QJsonDocument(object).toJson(QJsonDocument::Compact), {{"Content-Type", "application/json"}}, false};
    }

    static QByteArray error(int code, const QByteArray &reason)
    {
        return R"({"error":{"code":)" + QByteArray::number(code) + R"(,"message":")" + reason + R"(","errors":[{"reason":")"
            + reason + R"("}]}})";
    }

    static bool hasHeader(const Reply &reply, const QByteArray &name)
    {
        return std::any_of(reply.headers.cbegin(), reply.headers.cend(), [&](const auto &header) { return header.first == name; });
    }

    static void write(QTcpSocket *socket, const Reply &reply)
    {
        QByteArray response = "HTTP/1.1 " + QByteArray::number(reply.status) + " Status\r\n";
        for (const auto &[name, value] : reply.headers)
            response += name + ": " + value + "\r\n";
        if (!reply.body.isEmpty() && !hasHeader(reply, "Content-Type"))
            response += "Content-Type: application/json\r\n";
        response += "Content-Length: " + QByteArray::number(reply.body.size()) + "\r\nConnection: close\r\n\r\n";
        socket->write(response + reply.body);
        socket->disconnectFromHost();
    }

    QTcpServer m_server;
    int m_counter = 0;
    int m_chunkCount = 0;
    QString m_code;
    QByteArray m_challenge;
    QString m_redirect;
};

} // namespace fourclip::test

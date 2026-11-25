#pragma once

#include "SigV4Signer.h"

#include <QCryptographicHash>
#include <QHash>
#include <QHostAddress>
#include <QMap>
#include <QPointer>
#include <QTcpServer>
#include <QTcpSocket>
#include <QTimeZone>
#include <QUrl>
#include <QLocale>
#include <QSet>
#include <QUrlQuery>

#include <cstdlib>
#include <functional>
#include <memory>
#include <utility>

namespace fourclip::test {

// Servidor S3 falso em 127.0.0.1 (porta livre), só com o que o envio multipart usa. Confere a
// assinatura SigV4 de cada pedido (com o próprio segredo), o SHA-256 e o Content-MD5 do corpo,
// guarda as partes e monta o objeto no Complete. Endereço no caminho (path-style).
class FakeS3Server
{
public:
    struct Request
    {
        QByteArray method;
        QString key;          // decodificada, sem o balde
        QUrlQuery query;
        QHash<QByteArray, QByteArray> headers; // nomes em minúsculas
        QByteArray body;
    };
    struct Object
    {
        QByteArray data;
        QByteArray etag;
        QByteArray contentType;
    };
    struct Upload
    {
        QString key;
        QMap<int, QByteArray> parts;
    };

    QString accessKey = QStringLiteral("AKIDFOURCLIPTESTE");
    QString secret = QStringLiteral("segredo/de+teste");
    QString region = QStringLiteral("us-east-1");
    QString bucket = QStringLiteral("gravacoes");

    QHash<QString, Object> objects;
    QHash<QString, Upload> uploads;
    QList<Request> requests;
    int badSignatures = 0;
    int listPageSize = 1000;
    int failPart = 0;      // número da parte que responde 500 (uma vez)
    QSet<int> failParts;   // cada uma responde 500 uma vez
    int hangPart = 0;      // número da parte que fica sem resposta
    int corruptSizeBy = 0; // o HEAD mente o tamanho (teste da conferência)
    QByteArray completeErrorCode; // o Complete responde 200 com este <Error> (uma vez)
    bool denyListParts = false;   // chave só de escrita: ListParts dá 403 AccessDenied
    bool keepAlive = false;       // conexão continua aberta depois da resposta (como o S3 de verdade)
    bool holdBucketList = false;  // o GET do balde (testar conexão) espera releaseHeld()
    bool holdAborts = false;      // o DELETE ?uploadId espera releaseHeld()
    QDateTime serverNow;          // válido: recusa assinatura com mais de 15 min de diferença
    qint64 bytesReceived = 0;     // tudo o que chegou pela rede (cabeçalhos e corpos)
    std::function<void(const Request &)> onRequest; // chamado quando cada pedido chega

    FakeS3Server()
    {
        QObject::connect(&m_server, &QTcpServer::newConnection, &m_server, [this] {
            while (QTcpSocket *socket = m_server.nextPendingConnection())
                accept(socket);
        });
        m_server.listen(QHostAddress::LocalHost, 0);
    }

    bool isListening() const { return m_server.isListening(); }
    QString endpoint() const { return QStringLiteral("http://127.0.0.1:%1").arg(m_server.serverPort()); }
    QList<Request> requestsOf(const QByteArray &method, const QString &param) const
    {
        QList<Request> found;
        for (const Request &request : requests) {
            if (request.method == method && (param.isEmpty() || request.query.hasQueryItem(param)))
                found.append(request);
        }
        return found;
    }
    QList<Request> partUploads() const { return requestsOf("PUT", QStringLiteral("partNumber")); }
    qsizetype heldCount() const { return m_held.size(); }
    // Responde os pedidos guardados (holdBucketList, holdAborts) cujo cliente ainda espera.
    void releaseHeld()
    {
        const QList<Held> held = std::exchange(m_held, {});
        for (const Held &each : held) {
            if (each.socket && each.socket->state() == QAbstractSocket::ConnectedState)
                write(each.socket, route(each.request), each.request.method == "HEAD");
        }
    }

private:
    struct Reply
    {
        int status = 200;
        QByteArray body;
        QList<QPair<QByteArray, QByteArray>> headers;
        bool hang = false;
    };

    void accept(QTcpSocket *socket)
    {
        auto buffer = std::make_shared<QByteArray>();
        QObject::connect(socket, &QTcpSocket::disconnected, socket, &QObject::deleteLater);
        QObject::connect(socket, &QTcpSocket::readyRead, socket, [this, socket, buffer] {
            const QByteArray data = socket->readAll();
            bytesReceived += data.size();
            buffer->append(data);
            QByteArray target;
            Request request;
            if (!parse(*buffer, request, target))
                return;
            buffer->clear();
            requests.append(request);
            if (onRequest)
                onRequest(request);
            if (isSkewed(request))
                return write(socket, {403, error("RequestTimeTooSkewed"), {{"Date", httpDate(serverNow)}}, false}, false);
            if (!verify(request, target))
                return write(socket, {403, error("SignatureDoesNotMatch"), {}, false}, request.method == "HEAD");
            if (isHeld(request))
                return m_held.append({socket, request});
            const Reply reply = route(request);
            if (!reply.hang)
                write(socket, reply, request.method == "HEAD");
        });
    }

    bool isHeld(const Request &request) const
    {
        const bool bucketList = request.method == "GET" && request.key.isEmpty();
        const bool abort = request.method == "DELETE" && request.query.hasQueryItem(QStringLiteral("uploadId"));
        return (holdBucketList && bucketList) || (holdAborts && abort);
    }

    bool isSkewed(const Request &request) const
    {
        if (!serverNow.isValid())
            return false;
        const QDateTime signedAt = QDateTime::fromString(QString::fromLatin1(request.headers.value("x-amz-date")),
            u"yyyyMMdd'T'HHmmss'Z'");
        return std::abs(QDateTime(signedAt.date(), signedAt.time(), QTimeZone::UTC).secsTo(serverNow)) > 15 * 60;
    }

    static QByteArray httpDate(const QDateTime &time)
    {
        return QLocale::c().toString(time.toUTC(), u"ddd, dd MMM yyyy HH:mm:ss 'GMT'").toLatin1();
    }

    static bool parse(const QByteArray &data, Request &request, QByteArray &target)
    {
        const qsizetype end = data.indexOf("\r\n\r\n");
        if (end < 0)
            return false;
        const QList<QByteArray> lines = data.left(end).split('\n');
        const QList<QByteArray> first = lines.value(0).trimmed().split(' ');
        request.method = first.value(0);
        target = first.value(1);
        for (qsizetype i = 1; i < lines.size(); ++i) {
            const qsizetype colon = lines.at(i).indexOf(':');
            if (colon > 0)
                request.headers.insert(lines.at(i).left(colon).trimmed().toLower(), lines.at(i).mid(colon + 1).trimmed());
        }
        const qsizetype length = request.headers.value("content-length").toLongLong();
        if (data.size() < end + 4 + length)
            return false;
        request.body = data.mid(end + 4, length);
        const QUrl url = QUrl::fromEncoded("http://local" + target);
        request.query = QUrlQuery(url);
        return true;
    }

    QString keyOf(const QByteArray &target) const
    {
        const QByteArray path = QByteArray::fromPercentEncoding(target.left(target.indexOf('?') < 0 ? target.size() : target.indexOf('?')));
        const QString decoded = QString::fromUtf8(path);
        const QString prefix = QLatin1Char('/') + bucket;
        return decoded.startsWith(prefix + QLatin1Char('/')) ? decoded.mid(prefix.size() + 1) : QString();
    }

    bool verify(Request &request, const QByteArray &target)
    {
        request.key = keyOf(target);
        const QByteArray authorization = request.headers.value("authorization");
        const qsizetype namesAt = authorization.indexOf("SignedHeaders=") + 14;
        const QList<QByteArray> names = authorization.mid(namesAt, authorization.indexOf(',', namesAt) - namesAt).split(';');
        HttpHeaders signedHeaders;
        for (const QByteArray &name : names)
            signedHeaders.append({name, request.headers.value(name)});
        const QByteArray payloadHash = request.headers.value("x-amz-content-sha256");
        const QDateTime time = QDateTime::fromString(QString::fromLatin1(request.headers.value("x-amz-date")), u"yyyyMMdd'T'HHmmss'Z'");
        const SigV4Signer signer({accessKey, secret, region});
        const QByteArray expected = signer.authorization(
            {request.method, QUrl::fromEncoded("http://local" + target), signedHeaders, payloadHash},
            QDateTime(time.date(), time.time(), QTimeZone::UTC));
        const bool bodyOk = payloadHash == SigV4Signer::UnsignedPayload || payloadHash == SigV4Signer::sha256Hex(request.body);
        if (expected != authorization || !bodyOk || !names.contains("host"))
            ++badSignatures;
        return expected == authorization && bodyOk;
    }

    Reply route(const Request &request)
    {
        if (request.key.isEmpty())
            return {200, "<ListBucketResult><Name>" + bucket.toUtf8() + "</Name><KeyCount>0</KeyCount></ListBucketResult>", {}, false};
        if (request.method == "POST" && request.query.hasQueryItem(QStringLiteral("uploads")))
            return initiate(request);
        if (request.method == "HEAD")
            return head(request);
        const QString uploadId = request.query.queryItemValue(QStringLiteral("uploadId"), QUrl::FullyDecoded);
        if (!uploads.contains(uploadId))
            return {404, error("NoSuchUpload"), {}, false};
        if (request.method == "PUT")
            return part(request, uploads[uploadId]);
        if (request.method == "GET" && denyListParts)
            return {403, error("AccessDenied"), {}, false};
        if (request.method == "GET")
            return listParts(request, uploads[uploadId]);
        if (request.method == "POST" && !completeErrorCode.isEmpty())
            return {200, error(std::exchange(completeErrorCode, {})), {}, false};
        if (request.method == "POST")
            return complete(request, uploadId);
        uploads.remove(uploadId);
        return {204, {}, {}, false};
    }

    Reply initiate(const Request &request)
    {
        const QString id = QStringLiteral("up/%1+x=").arg(++m_nextUpload);
        uploads.insert(id, {request.key, {}});
        m_contentTypes.insert(id, request.headers.value("content-type"));
        return {200, "<InitiateMultipartUploadResult><Bucket>" + bucket.toUtf8() + "</Bucket><UploadId>" + id.toUtf8()
                + "</UploadId></InitiateMultipartUploadResult>", {}, false};
    }

    Reply part(const Request &request, Upload &upload)
    {
        const int number = request.query.queryItemValue(QStringLiteral("partNumber")).toInt();
        if (number == hangPart)
            return {200, {}, {}, true};
        if (number == failPart || failParts.remove(number)) {
            if (number == failPart)
                failPart = 0;
            return {500, error("InternalError"), {}, false};
        }
        const QByteArray md5 = QCryptographicHash::hash(request.body, QCryptographicHash::Md5);
        if (request.headers.value("content-md5") != md5.toBase64())
            return {400, error("BadDigest"), {}, false};
        upload.parts.insert(number, request.body);
        return {200, {}, {{"ETag", '"' + md5.toHex() + '"'}}, false};
    }

    Reply listParts(const Request &request, const Upload &upload) const
    {
        const int marker = request.query.queryItemValue(QStringLiteral("part-number-marker")).toInt();
        QByteArray body = "<ListPartsResult>";
        int listed = 0;
        int last = 0;
        bool truncated = false;
        for (auto it = upload.parts.cbegin(); it != upload.parts.cend(); ++it) {
            if (it.key() <= marker)
                continue;
            if (listed == listPageSize) {
                truncated = true;
                break;
            }
            body += "<Part><PartNumber>" + QByteArray::number(it.key()) + "</PartNumber><ETag>&quot;"
                + QCryptographicHash::hash(it.value(), QCryptographicHash::Md5).toHex() + "&quot;</ETag><Size>"
                + QByteArray::number(it.value().size()) + "</Size></Part>";
            ++listed;
            last = it.key();
        }
        body += "<IsTruncated>" + QByteArray(truncated ? "true" : "false") + "</IsTruncated><NextPartNumberMarker>"
            + QByteArray::number(last) + "</NextPartNumberMarker></ListPartsResult>";
        return {200, body, {}, false};
    }

    Reply complete(const Request &request, const QString &uploadId)
    {
        const Upload upload = uploads.take(uploadId);
        QByteArray data;
        QByteArray md5s;
        for (auto it = upload.parts.cbegin(); it != upload.parts.cend(); ++it) {
            const QByteArray md5 = QCryptographicHash::hash(it.value(), QCryptographicHash::Md5);
            if (!request.body.contains("<ETag>\"" + md5.toHex() + "\"</ETag>") && !request.body.contains("<ETag>&quot;" + md5.toHex()))
                return {400, error("InvalidPart"), {}, false};
            data += it.value();
            md5s += md5;
        }
        const QByteArray etag = '"' + QCryptographicHash::hash(md5s, QCryptographicHash::Md5).toHex() + '-'
            + QByteArray::number(upload.parts.size()) + '"';
        objects.insert(upload.key, {data, etag, m_contentTypes.value(uploadId)});
        return {200, "<CompleteMultipartUploadResult><Key>" + upload.key.toUtf8() + "</Key><ETag>&quot;"
                + etag.mid(1, etag.size() - 2) + "&quot;</ETag></CompleteMultipartUploadResult>", {}, false};
    }

    Reply head(const Request &request) const
    {
        if (!objects.contains(request.key))
            return {404, {}, {}, false};
        const Object &object = objects.value(request.key);
        return {200, {}, {{"Content-Length", QByteArray::number(object.data.size() + corruptSizeBy)}, {"ETag", object.etag}}, false};
    }

    static QByteArray error(const QByteArray &code)
    {
        return "<?xml version=\"1.0\" encoding=\"UTF-8\"?><Error><Code>" + code + "</Code><Message>" + code + "</Message></Error>";
    }

    void write(QTcpSocket *socket, const Reply &reply, bool head) const
    {
        QByteArray response = "HTTP/1.1 " + QByteArray::number(reply.status) + " Status\r\n";
        bool hasLength = false;
        for (const auto &[name, value] : reply.headers) {
            response += name + ": " + value + "\r\n";
            hasLength = hasLength || name == "Content-Length";
        }
        if (!hasLength)
            response += "Content-Length: " + QByteArray::number(reply.body.size()) + "\r\n";
        response += keepAlive ? "Connection: keep-alive\r\n\r\n" : "Connection: close\r\n\r\n";
        if (!head)
            response += reply.body;
        socket->write(response);
        if (!keepAlive)
            socket->disconnectFromHost();
    }

    struct Held
    {
        QPointer<QTcpSocket> socket;
        Request request;
    };

    QTcpServer m_server;
    QList<Held> m_held;
    int m_nextUpload = 0;
    QHash<QString, QByteArray> m_contentTypes;
};

} // namespace fourclip::test

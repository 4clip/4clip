#include "S3Client.h"

#include "CloudClock.h"
#include "Logging.h"
#include "PacedBody.h"

#include <QLocale>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QTimeZone>

#include <utility>

namespace fourclip {

namespace {

constexpr const char *CancelledProperty = "fourclipCancelled";
const QByteArray HeadMethod = QByteArrayLiteral("HEAD");

QNetworkRequest networkRequest(const QUrl &url, const HttpHeaders &headers, const QByteArray &body)
{
    QNetworkRequest request(url);
    request.setTransferTimeout(S3Client::TransferTimeoutMs);
    // Um redirecionamento levaria o pedido assinado para outro endereço: vira erro.
    request.setAttribute(QNetworkRequest::RedirectPolicyAttribute, QNetworkRequest::ManualRedirectPolicy);
    request.setAttribute(QNetworkRequest::CacheLoadControlAttribute, QNetworkRequest::AlwaysNetwork);
    request.setAttribute(QNetworkRequest::CookieLoadControlAttribute, QNetworkRequest::Manual);
    request.setAttribute(QNetworkRequest::CookieSaveControlAttribute, QNetworkRequest::Manual);
    for (const auto &[name, value] : headers) {
        if (name.toLower() != "host") // o Qt monta o Host da URL, igual ao assinado
            request.setRawHeader(name, value);
    }
    if (!body.isEmpty()) // o corpo pode ir por um QIODevice (PacedBody): o tamanho vai à frente
        request.setHeader(QNetworkRequest::ContentLengthHeader, body.size());
    return request;
}

// Cabeçalho Date ("Sun, 15 Nov 2026 14:00:00 GMT"): o Qt só lê o RFC 2822 com fuso numérico.
QDateTime httpDate(const QByteArray &text)
{
    const QString value = QString::fromLatin1(text).trimmed();
    const QDateTime numeric = QDateTime::fromString(value, Qt::RFC2822Date);
    if (numeric.isValid())
        return numeric;
    const QDateTime gmt = QLocale::c().toDateTime(value, QStringLiteral("ddd, dd MMM yyyy HH:mm:ss 'GMT'"));
    return gmt.isValid() ? QDateTime(gmt.date(), gmt.time(), QTimeZone::UTC) : QDateTime();
}

S3Response responseOf(QNetworkReply *reply, bool cancelled)
{
    S3Response response;
    response.cancelled = cancelled;
    response.status = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
    if (reply->isOpen()) // abortado: fechado, sem corpo
        response.body = reply->readAll();
    for (const auto &[name, value] : reply->rawHeaderPairs())
        response.headers.insert(name.toLower(), value);
    if (response.status == 0)
        response.networkError = reply->errorString();
    return response;
}

} // namespace

bool S3Response::isTransient() const
{
    if (cancelled)
        return false;
    return status == 0 || status >= 500 || status == 429 || status == 408;
}

S3Client::S3Client(const Dependencies &dependencies, QObject *parent)
    : QObject(parent)
    , m_network(dependencies.network)
    , m_clock(dependencies.clock)
    , m_limiter(dependencies.limiter)
{ }

QUrl S3Client::urlFor(const S3Call &call) const
{
    QUrl url = m_config.objectUrl(call.key);
    QByteArrayList parts;
    for (const auto &[name, value] : call.query)
        parts.append(SigV4Signer::encodeQueryValue(name.toUtf8()) + '='
            + SigV4Signer::encodeQueryValue(value.toUtf8()));
    if (!parts.isEmpty())
        url.setQuery(QString::fromLatin1(parts.join('&')), QUrl::StrictMode);
    return url;
}

S3Client::~S3Client()
{
    for (const QPointer<QNetworkReply> &reply : std::as_const(m_pending)) {
        if (!reply)
            continue;
        reply->disconnect(this);
        reply->abort();
        reply->deleteLater();
    }
}

void S3Client::send(const S3Call &call, Done done)
{
    QNetworkReply *reply = start(call);
    m_pending.append(reply);
    if (call.lane == RequestLane::Transfer)
        m_transfers.append(reply);
    connect(reply, &QNetworkReply::finished, this, [this, reply, done = std::move(done)] {
        m_pending.removeAll(reply);
        m_transfers.removeAll(reply);
        const bool cancelled = reply->property(CancelledProperty).toBool();
        const S3Response response = responseOf(reply, cancelled);
        reply->deleteLater();
        followServerClock(response);
        if (!cancelled) {
            done(response);
            return;
        }
        // abort() termina o pedido na hora, ainda dentro de cancel(): a resposta vai depois.
        QMetaObject::invokeMethod(this, [done, response] { done(response); }, Qt::QueuedConnection);
    });
}

QNetworkReply *S3Client::start(const S3Call &call)
{
    const QUrl url = urlFor(call);
    const QNetworkRequest request = networkRequest(url, signedHeaders(call, url), call.body);
    // HEAD pelo método próprio: como pedido "custom", o Qt esperaria o corpo que o
    // Content-Length anuncia e o pedido ficaria parado até o tempo esgotar.
    if (call.method == HeadMethod)
        return m_network->head(request);
    if (call.lane != RequestLane::Transfer || call.body.isEmpty() || !m_limiter)
        return m_network->sendCustomRequest(request, call.method, call.body);
    auto *body = new PacedBody(call.body, m_limiter, m_clock);
    QNetworkReply *reply = m_network->sendCustomRequest(request, call.method, body);
    body->setParent(reply); // o Qt lê o corpo até o pedido terminar
    return reply;
}

void S3Client::cancel()
{
    const QList<QPointer<QNetworkReply>> transfers = std::exchange(m_transfers, {});
    for (const QPointer<QNetworkReply> &reply : transfers) {
        if (!reply)
            continue;
        reply->setProperty(CancelledProperty, true);
        reply->abort();
    }
}

void S3Client::followServerClock(const S3Response &response)
{
    if (!response.body.contains("<Code>RequestTimeTooSkewed</Code>"))
        return;
    const QDateTime server = httpDate(response.headers.value("date"));
    if (!server.isValid())
        return;
    m_skewMs = m_clock->now().msecsTo(server);
    qCWarning(lcCloud) << "S3: relógio deste computador difere do servidor em" << m_skewMs / 1000
                       << "s; ajustando a assinatura";
}

HttpHeaders S3Client::signedHeaders(const S3Call &call, const QUrl &url) const
{
    const SigV4Signer signer({m_config.accessKey, m_config.secretKey, m_config.effectiveRegion()});
    const QByteArray payloadHash = call.payloadHash.isEmpty() ? SigV4Signer::sha256Hex(call.body) : call.payloadHash;
    return signer.sign({call.method, url, call.headers, payloadHash}, m_clock->now().addMSecs(m_skewMs));
}

} // namespace fourclip

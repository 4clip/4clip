#include "S3Client.h"

#include "CloudClock.h"

#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <utility>

namespace take {

namespace {

constexpr const char *CancelledProperty = "takeCancelled";

QNetworkRequest networkRequest(const QUrl &url, const HttpHeaders &headers)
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
    return request;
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

S3Client::S3Client(QNetworkAccessManager *network, CloudClock *clock, QObject *parent)
    : QObject(parent)
    , m_network(network)
    , m_clock(clock)
{ }

QUrl S3Client::urlFor(const S3Call &call) const
{
    QUrl url = m_config.objectUrl(call.key);
    QByteArrayList parts;
    for (const auto &[name, value] : call.query)
        parts.append(SigV4Signer::uriEncode(name.toUtf8(), false) + '=' + SigV4Signer::uriEncode(value.toUtf8(), false));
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
    const QUrl url = urlFor(call);
    QNetworkReply *reply = m_network->sendCustomRequest(
        networkRequest(url, signedHeaders(call, url)), call.method, call.body);
    m_pending.append(reply);
    connect(reply, &QNetworkReply::finished, this, [this, reply, done = std::move(done)] {
        m_pending.removeAll(reply);
        const bool cancelled = reply->property(CancelledProperty).toBool();
        const S3Response response = responseOf(reply, cancelled);
        reply->deleteLater();
        if (!cancelled) {
            done(response);
            return;
        }
        // abort() termina o pedido na hora, ainda dentro de cancel(): a resposta vai depois.
        QMetaObject::invokeMethod(this, [done, response] { done(response); }, Qt::QueuedConnection);
    });
}

void S3Client::cancel()
{
    const QList<QPointer<QNetworkReply>> pending = std::exchange(m_pending, {});
    for (const QPointer<QNetworkReply> &reply : pending) {
        if (!reply)
            continue;
        reply->setProperty(CancelledProperty, true);
        reply->abort();
    }
}

HttpHeaders S3Client::signedHeaders(const S3Call &call, const QUrl &url) const
{
    const SigV4Signer signer({m_config.accessKey, m_config.secretKey, m_config.effectiveRegion()});
    const QByteArray payloadHash = call.payloadHash.isEmpty() ? SigV4Signer::sha256Hex(call.body) : call.payloadHash;
    return signer.sign({call.method, url, call.headers, payloadHash}, m_clock->now());
}

} // namespace take

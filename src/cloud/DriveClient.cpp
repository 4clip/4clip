#include "DriveClient.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>

#include <utility>

namespace take {

namespace {

constexpr const char *CancelledProperty = "takeCancelled";
constexpr int Unauthorized = 401;

QNetworkRequest networkRequest(const DriveCall &call, const QString &token)
{
    QNetworkRequest request(call.url);
    request.setTransferTimeout(DriveClient::TransferTimeoutMs);
    // 308 é "continua o envio" no Drive, não redirecionamento; e o token não segue para outro endereço.
    request.setAttribute(QNetworkRequest::RedirectPolicyAttribute, QNetworkRequest::ManualRedirectPolicy);
    request.setAttribute(QNetworkRequest::CacheLoadControlAttribute, QNetworkRequest::AlwaysNetwork);
    request.setAttribute(QNetworkRequest::CookieLoadControlAttribute, QNetworkRequest::Manual);
    request.setAttribute(QNetworkRequest::CookieSaveControlAttribute, QNetworkRequest::Manual);
    request.setRawHeader("Authorization", "Bearer " + token.toUtf8());
    request.setHeader(QNetworkRequest::ContentLengthHeader, call.body.size());
    for (const auto &[name, value] : call.headers)
        request.setRawHeader(name, value);
    return request;
}

DriveResponse responseOf(QNetworkReply *reply, bool cancelled)
{
    DriveResponse response;
    response.cancelled = cancelled;
    response.status = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
    if (reply->isOpen())
        response.body = reply->readAll();
    for (const auto &[name, value] : reply->rawHeaderPairs())
        response.headers.insert(name.toLower(), value);
    if (response.status == 0)
        response.networkError = reply->errorString();
    return response;
}

} // namespace

QJsonObject DriveResponse::json() const
{
    return QJsonDocument::fromJson(body).object();
}

QString DriveResponse::errorReason() const
{
    const QJsonArray errors = json().value(QStringLiteral("error")).toObject().value(QStringLiteral("errors")).toArray();
    return errors.first().toObject().value(QStringLiteral("reason")).toString();
}

QString DriveResponse::errorMessage() const
{
    return json().value(QStringLiteral("error")).toObject().value(QStringLiteral("message")).toString();
}

DriveClient::DriveClient(QNetworkAccessManager *network, AccessTokenSource *tokens, QObject *parent)
    : QObject(parent)
    , m_network(network)
    , m_tokens(tokens)
{ }

DriveClient::~DriveClient()
{
    for (const QPointer<QNetworkReply> &reply : std::as_const(m_pending)) {
        if (!reply)
            continue;
        reply->disconnect(this);
        reply->abort();
        reply->deleteLater();
    }
}

void DriveClient::send(const DriveCall &call, Done done)
{
    requestToken(call, OnUnauthorized::RenewAndRepeat, std::move(done));
}

void DriveClient::requestToken(const DriveCall &call, OnUnauthorized onUnauthorized, Done done)
{
    const quint64 generation = m_generation;
    auto next = [self = QPointer<DriveClient>(this), generation, call, onUnauthorized, done = std::move(done)](
                    const AccessToken &token) {
        if (!self)
            return;
        DriveResponse response;
        response.cancelled = generation != self->m_generation;
        if (!token.ok())
            response.token = token;
        if (response.cancelled || !token.ok())
            return done(response);
        self->sendWithToken(call, token.value, onUnauthorized, done);
    };
    m_tokens->accessToken(std::move(next));
}

void DriveClient::sendWithToken(const DriveCall &call, const QString &token, OnUnauthorized onUnauthorized, Done done)
{
    QNetworkReply *reply = m_network->sendCustomRequest(networkRequest(call, token), call.method, call.body);
    m_pending.append(reply);
    connect(reply, &QNetworkReply::finished, this, [this, reply, call, onUnauthorized, done = std::move(done)]() mutable {
        m_pending.removeAll(reply);
        const bool cancelled = reply->property(CancelledProperty).toBool();
        DriveResponse response = responseOf(reply, cancelled);
        reply->deleteLater();
        if (cancelled)
            return answerLater(std::move(done), std::move(response));
        if (response.status != Unauthorized || onUnauthorized == OnUnauthorized::Answer)
            return done(response);
        // Token recusado (revogado ou vencido antes da hora): renova e tenta uma vez mais.
        m_tokens->invalidateAccessToken();
        requestToken(call, OnUnauthorized::Answer, std::move(done));
    });
}

void DriveClient::cancel()
{
    ++m_generation;
    const QList<QPointer<QNetworkReply>> pending = std::exchange(m_pending, {});
    for (const QPointer<QNetworkReply> &reply : pending) {
        if (!reply)
            continue;
        reply->setProperty(CancelledProperty, true);
        reply->abort();
    }
}

void DriveClient::answerLater(Done done, DriveResponse response)
{
    // abort() termina o pedido na hora, ainda dentro de cancel(): a resposta vai depois.
    QMetaObject::invokeMethod(this, [done = std::move(done), response = std::move(response)] { done(response); },
        Qt::QueuedConnection);
}

} // namespace take

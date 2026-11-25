#include "DriveClient.h"

#include "PacedBody.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>

#include <utility>

namespace fourclip {

namespace {

constexpr const char *CancelledProperty = "fourclipCancelled";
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

DriveClient::DriveClient(const Dependencies &dependencies, QObject *parent)
    : QObject(parent)
    , m_network(dependencies.network)
    , m_tokens(dependencies.tokens)
    , m_clock(dependencies.clock)
    , m_limiter(dependencies.limiter)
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
        response.cancelled = call.lane == RequestLane::Transfer && generation != self->m_generation;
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
    QNetworkReply *reply = start(call, token);
    m_pending.append(reply);
    if (call.lane == RequestLane::Transfer)
        m_transfers.append(reply);
    connect(reply, &QNetworkReply::finished, this, [this, reply, call, onUnauthorized, done = std::move(done)]() mutable {
        m_pending.removeAll(reply);
        m_transfers.removeAll(reply);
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

QNetworkReply *DriveClient::start(const DriveCall &call, const QString &token)
{
    const QNetworkRequest request = networkRequest(call, token);
    if (call.lane != RequestLane::Transfer || call.body.isEmpty() || !m_limiter)
        return m_network->sendCustomRequest(request, call.method, call.body);
    auto *body = new PacedBody(call.body, m_limiter, m_clock);
    QNetworkReply *reply = m_network->sendCustomRequest(request, call.method, body);
    body->setParent(reply); // o Qt lê o corpo até o pedido terminar
    return reply;
}

void DriveClient::cancel()
{
    ++m_generation;
    const QList<QPointer<QNetworkReply>> transfers = std::exchange(m_transfers, {});
    for (const QPointer<QNetworkReply> &reply : transfers) {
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

} // namespace fourclip

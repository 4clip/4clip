#include "WebhookSender.h"

#include <QElapsedTimer>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QTimer>

#include <memory>

namespace fourclip {

namespace {

// O que cada pedido em andamento acumula até terminar.
struct Pending
{
    QElapsedTimer clock;
    QByteArray body;
    bool timedOut = false;
};

QNetworkRequest networkRequest(const WebhookRequest &request)
{
    QNetworkRequest net(request.url);
    // Nenhum redirecionamento é seguido: um 3xx para outro servidor levaria o corpo assinado
    // embora, e num 301/302/303 o Qt repete como GET sem corpo (o 200 do destino diria
    // "entregue" sem o evento ter chegado). O 3xx volta como falha e a tela pede outra URL.
    net.setAttribute(QNetworkRequest::RedirectPolicyAttribute, QNetworkRequest::ManualRedirectPolicy);
    net.setAttribute(QNetworkRequest::CacheLoadControlAttribute, QNetworkRequest::AlwaysNetwork);
    net.setAttribute(QNetworkRequest::CookieLoadControlAttribute, QNetworkRequest::Manual);
    net.setAttribute(QNetworkRequest::CookieSaveControlAttribute, QNetworkRequest::Manual);
    for (const auto &[name, value] : request.headers)
        net.setRawHeader(name, value);
    return net;
}

// Lê o que chegou, mas só guarda o começo: um servidor que responde megabytes não enche a memória.
void keepStart(QNetworkReply *reply, Pending &pending)
{
    if (!reply->isOpen())
        return; // abortado pelo tempo limite
    const QByteArray chunk = reply->readAll();
    const qsizetype room = WebhookSender::MaxResponseBytes - pending.body.size();
    if (room > 0)
        pending.body.append(chunk.left(room));
}

bool isRedirect(int statusCode)
{
    return statusCode >= 300 && statusCode < 400;
}

QString redirectError(QNetworkReply *reply)
{
    const QUrl target = reply->url().resolved(reply->attribute(QNetworkRequest::RedirectionTargetAttribute).toUrl());
    return WebhookSender::tr("Redirecionado para %1: atualize a URL do webhook")
        .arg(target.toString(QUrl::RemoveUserInfo | QUrl::RemoveQuery));
}

WebhookResponse responseOf(QNetworkReply *reply, const Pending &pending)
{
    WebhookResponse response;
    response.statusCode = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
    response.durationMs = pending.clock.elapsed();
    response.body = pending.body;
    response.timedOut = pending.timedOut;
    if (response.statusCode == 0)
        response.error = reply->errorString();
    else if (isRedirect(response.statusCode))
        response.error = redirectError(reply);
    return response;
}

} // namespace

WebhookSender::WebhookSender(QObject *parent)
    : QObject(parent)
    , m_network(new QNetworkAccessManager(this))
{ }

void WebhookSender::send(const WebhookRequest &request, Done done)
{
    auto pending = std::make_shared<Pending>();
    pending->clock.start();
    QNetworkReply *reply = m_network->sendCustomRequest(networkRequest(request), request.method, request.body);
    connect(reply, &QNetworkReply::readyRead, reply, [reply, pending] { keepStart(reply, *pending); });
    // Prazo total (não só sem dados): um servidor que responde a conta-gotas também para.
    QTimer::singleShot(request.timeoutMs, reply, [reply, pending] {
        pending->timedOut = true;
        reply->abort();
    });
    connect(reply, &QNetworkReply::finished, this, [reply, pending, done = std::move(done)] {
        keepStart(reply, *pending);
        const WebhookResponse response = responseOf(reply, *pending);
        reply->deleteLater();
        done(response);
    });
}

} // namespace fourclip

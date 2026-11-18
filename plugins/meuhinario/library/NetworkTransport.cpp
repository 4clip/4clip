#include "NetworkTransport.h"

#include "LibraryLogging.h"

#include <QCoreApplication>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QPointer>

namespace take::meuhinario {

NetworkTransport::NetworkTransport(const Options &options, QObject *parent)
    : QObject(parent)
    , m_options(options)
    , m_network(new QNetworkAccessManager(this))
{
    const QString version = m_options.appVersion.isEmpty() ? QCoreApplication::applicationVersion()
                                                           : m_options.appVersion;
    m_userAgent = QStringLiteral("Take/%1 MeuHinarioPlugin").arg(version).toUtf8();
    m_network->setTransferTimeout(m_options.timeoutMs);
}

void NetworkTransport::send(const ApiRequest &request, const QObject *context, TransportCallback done)
{
    QNetworkReply *reply = dispatch(request);
    const QPointer<const QObject> guard(context);
    const QString route = routeOf(request);
    connect(reply, &QNetworkReply::finished, reply, [reply, guard, route, done = std::move(done)] {
        reply->deleteLater();
        const ApiResponse response = responseOf(reply);
        qCDebug(lcMeuHinario) << route << response.status << response.networkError;
        if (guard)
            done(response);
    });
}

QUrl NetworkTransport::urlFor(const ApiRequest &request) const
{
    QUrl url = m_options.baseUrl;
    QString basePath = url.path();
    if (basePath.endsWith(QLatin1Char('/')))
        basePath.chop(1);
    url.setPath(basePath + request.path);
    url.setQuery(request.query);
    return url;
}

QNetworkReply *NetworkTransport::dispatch(const ApiRequest &request)
{
    QNetworkRequest http(urlFor(request));
    http.setRawHeader("Accept", "application/json");
    http.setRawHeader("User-Agent", m_userAgent);
    if (!request.bearerToken.isEmpty())
        http.setRawHeader("Authorization", "Bearer " + request.bearerToken.toUtf8());
    for (const auto &[name, value] : request.headers)
        http.setRawHeader(name, value);

    switch (request.method) {
    case HttpMethod::Post:
        http.setHeader(QNetworkRequest::ContentTypeHeader, QByteArrayLiteral("application/json"));
        return m_network->post(http, request.jsonBody);
    case HttpMethod::Delete: return m_network->deleteResource(http);
    case HttpMethod::Get: break;
    }
    return m_network->get(http);
}

ApiResponse NetworkTransport::responseOf(QNetworkReply *reply)
{
    ApiResponse response;
    response.status = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
    response.body = reply->readAll();
    response.contentType = reply->header(QNetworkRequest::ContentTypeHeader).toByteArray();
    if (!response.reachedServer())
        response.networkError = reply->errorString();
    return response;
}

} // namespace take::meuhinario

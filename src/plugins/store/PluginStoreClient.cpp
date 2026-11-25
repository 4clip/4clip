#include "PluginStoreClient.h"

#include "PackageDownload.h"
#include "StoreErrors.h"
#include "StoreJson.h"
#include "StoreLogging.h"
#include "StoreReply.h"

#include <QDir>
#include <QNetworkAccessManager>
#include <QNetworkReply>

namespace fourclip::store {

namespace {

constexpr std::chrono::seconds JsonTimeout{15};
constexpr qint64 MaxJsonSize = qint64(8) * 1024 * 1024;

} // namespace

PluginStoreClient::PluginStoreClient(QNetworkAccessManager *network, QObject *parent)
    : QObject(parent), m_network(network), m_downloadDirectory(QDir::tempPath())
{
    Q_ASSERT(network);
}

PluginStoreClient::~PluginStoreClient() = default;

void PluginStoreClient::setBaseUrl(const QUrl &base)
{
    if (base == m_endpoints.base())
        return;
    delete m_catalogReply;
    delete m_detailsReply;
    m_endpoints = StoreEndpoints(base);
    setStatus(m_endpoints.isConfigured() ? Status::Idle : Status::NotConfigured);
}

QString PluginStoreClient::configurationProblem() const
{
    if (!m_endpoints.isConfigured())
        return errors::notConfigured();
    if (!StoreEndpoints::isAllowed(m_endpoints.base()))
        return errors::unsafeAddress();
    return {};
}

void PluginStoreClient::fetchCatalog()
{
    if (const QString problem = configurationProblem(); !problem.isEmpty()) {
        setStatus(m_endpoints.isConfigured() ? Status::Unavailable : Status::NotConfigured, problem);
        return;
    }
    delete m_catalogReply;
    setStatus(Status::Loading);
    m_catalogReply = getJson(m_endpoints.catalog(m_query), [this](const QString &failure, const QByteArray &body) {
        finishCatalog(failure, body);
    });
}

void PluginStoreClient::fetchDetails(const QString &pluginId)
{
    QString problem = configurationProblem();
    if (problem.isEmpty() && !json::isPluginId(pluginId))
        problem = errors::notFound();
    if (!problem.isEmpty()) {
        emit detailsFailed(pluginId, problem);
        return;
    }
    delete m_detailsReply;
    m_detailsReply = getJson(m_endpoints.details(pluginId, m_query),
                             [this, pluginId](const QString &failure, const QByteArray &body) {
                                 finishDetails(pluginId, failure, body);
                             });
}

void PluginStoreClient::downloadPackage(const QString &pluginId, const StoreRelease &release)
{
    cancelDownload(pluginId);
    QString problem = configurationProblem();
    const QUrl url = m_endpoints.resolve(release.url);
    if (problem.isEmpty() && url.isEmpty()) {
        qCWarning(lcPluginStore) << "Pacote com endereço recusado:" << release.url.toDisplayString();
        problem = errors::unsafePackageAddress();
    }
    if (!problem.isEmpty()) {
        emit downloadFailed(pluginId, problem);
        return;
    }
    auto *download = new PackageDownload(release, m_downloadDirectory, this);
    watchDownload(pluginId, download);
    download->start(*m_network, url);
}

void PluginStoreClient::cancelDownload(const QString &pluginId)
{
    delete m_downloads.take(pluginId);
}

StoreReply *PluginStoreClient::getJson(const QUrl &url, JsonHandler handler)
{
    QNetworkRequest request = StoreReply::request(url, JsonTimeout);
    request.setRawHeader("Accept", "application/json");
    if (!m_query.language.isEmpty())
        request.setRawHeader("Accept-Language", m_query.language.toUtf8());
    auto *reply = new StoreReply(m_network->get(request), this);
    connect(&reply->reply(), &QNetworkReply::downloadProgress, reply, [reply](qint64 received) {
        if (received > MaxJsonSize)
            reply->fail(json::invalidDataMessage());
    });
    connect(reply, &StoreReply::finished, this, [reply, handler = std::move(handler)] {
        reply->deleteLater();
        const QString failure = reply->failure();
        handler(failure, failure.isEmpty() ? reply->reply().readAll() : QByteArray());
    });
    return reply;
}

void PluginStoreClient::finishCatalog(const QString &failure, const QByteArray &body)
{
    StoreResult<StoreCatalog> catalog = failure.isEmpty() ? StoreCatalog::parse(body)
                                                          : StoreResult<StoreCatalog>::failure(failure);
    if (!catalog.ok()) {
        qCWarning(lcPluginStore) << "Catálogo indisponível:" << catalog.error();
        setStatus(Status::Unavailable, catalog.error());
        return;
    }
    setStatus(Status::Ready);
    emit catalogLoaded(catalog.value());
}

void PluginStoreClient::finishDetails(const QString &pluginId, const QString &failure, const QByteArray &body)
{
    StoreResult<StorePluginDetails> details = failure.isEmpty()
        ? StorePluginDetails::parse(body)
        : StoreResult<StorePluginDetails>::failure(failure);
    if (details.ok() && details.value().id != pluginId)
        details = StoreResult<StorePluginDetails>::failure(json::invalidDataMessage());
    if (!details.ok()) {
        emit detailsFailed(pluginId, details.error());
        return;
    }
    emit detailsLoaded(details.value());
}

void PluginStoreClient::watchDownload(const QString &pluginId, PackageDownload *download)
{
    m_downloads.insert(pluginId, download);
    connect(download, &PackageDownload::progress, this, [this, pluginId](qint64 received, qint64 total) {
        emit downloadProgress(pluginId, received, total);
    });
    connect(download, &PackageDownload::finished, this, [this, pluginId, download](const QString &file) {
        m_downloads.remove(pluginId);
        download->deleteLater();
        emit downloadFinished(pluginId, file);
    });
    connect(download, &PackageDownload::failed, this, [this, pluginId, download](const QString &reason) {
        m_downloads.remove(pluginId);
        download->deleteLater();
        emit downloadFailed(pluginId, reason);
    });
}

void PluginStoreClient::setStatus(Status status, const QString &reason)
{
    if (status == m_status && reason == m_unavailableReason)
        return;
    m_status = status;
    m_unavailableReason = reason;
    emit statusChanged();
}

} // namespace fourclip::store

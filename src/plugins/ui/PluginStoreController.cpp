#include "PluginStoreController.h"

#include "ExternalPluginsController.h"
#include "Logging.h"
#include "PluginStoreClient.h"
#include "StoreDetailsView.h"
#include "StoreListing.h"
#include "StorePackageCheck.h"

#include <QFile>
#include <QSettings>

namespace take {

using Status = store::PluginStoreClient::Status;

namespace {

const QString StoreUrlKey = QStringLiteral("plugins/storeUrl");

} // namespace

PluginStoreController::PluginStoreController(const Dependencies &dependencies, QObject *parent)
    : QObject(parent)
    , m_settings(dependencies.settings)
    , m_installed(dependencies.installed)
    , m_client(new store::PluginStoreClient(dependencies.network, this))
{
    Q_ASSERT(m_settings && m_installed && dependencies.network);
    m_query.takeVersion = dependencies.takeVersion;
    m_query.platform = dependencies.platform;
    m_client->setQuery(m_query);
    if (!dependencies.downloadDirectory.isEmpty())
        m_client->setDownloadDirectory(dependencies.downloadDirectory);
    m_client->setBaseUrl(QUrl(url()));
    connectClient();
    connect(m_installed, &ExternalPluginsController::changed, this, &PluginStoreController::pluginsChanged);
}

QString PluginStoreController::url() const
{
    return m_settings->value(StoreUrlKey).toString();
}

void PluginStoreController::setUrl(const QString &url)
{
    const QString trimmed = url.trimmed();
    if (trimmed == this->url())
        return;
    m_settings->setValue(StoreUrlKey, trimmed);
    m_client->setBaseUrl(QUrl(trimmed));
    setCatalog({});
    setDetails({});
    emit urlChanged();
    refresh();
}

QString PluginStoreController::status() const
{
    switch (m_client->status()) {
    case Status::NotConfigured:
        return QStringLiteral("notConfigured");
    case Status::Idle:
        return QStringLiteral("idle");
    case Status::Loading:
        return QStringLiteral("loading");
    case Status::Ready:
        return QStringLiteral("ready");
    case Status::Unavailable:
        break;
    }
    return QStringLiteral("unavailable");
}

QString PluginStoreController::unavailableReason() const
{
    return m_client->unavailableReason();
}

QVariantList PluginStoreController::plugins() const
{
    return StoreListing::merge(m_catalog,
                               {[this](const QString &id) { return m_installed->installedVersion(id); },
                                [this](const QUrl &url) { return m_client->resolveUrl(url); }});
}

void PluginStoreController::refresh()
{
    m_client->fetchCatalog();
}

void PluginStoreController::loadDetails(const QString &pluginId)
{
    setDetails({{QStringLiteral("id"), pluginId}, {QStringLiteral("loading"), true}});
    m_client->fetchDetails(pluginId);
}

bool PluginStoreController::install(const QString &pluginId)
{
    const store::StoreCatalogEntry *entry = m_catalog.find(pluginId);
    if (!entry)
        return fail(tr("O plugin %1 não está no catálogo da loja.").arg(pluginId));
    if (!StoreListing::isCompatible(entry->latest) || entry->recalled.contains(entry->latest.version))
        return fail(tr("%1 %2 não pode ser instalado nesta versão do Take.").arg(entry->name, entry->latest.version));
    if (m_downloads.contains(pluginId))
        return false;
    qCInfo(lcPlugins) << "Baixando da loja:" << pluginId << entry->latest.version;
    setProgress(pluginId, 0, entry->latest.size);
    m_client->downloadPackage(pluginId, entry->latest);
    return true;
}

void PluginStoreController::cancel(const QString &pluginId)
{
    m_client->cancelDownload(pluginId);
    if (m_downloads.remove(pluginId) > 0)
        emit downloadsChanged();
}

void PluginStoreController::setLanguage(const QString &code)
{
    QString language = code;
    language.replace(QLatin1Char('_'), QLatin1Char('-'));
    if (language == m_query.language)
        return;
    m_query.language = language;
    m_client->setQuery(m_query);
    if (m_client->status() == Status::Ready)
        refresh();
    const QString detailsId = m_details.value(QStringLiteral("id")).toString();
    if (!detailsId.isEmpty())
        loadDetails(detailsId);
}

void PluginStoreController::connectClient()
{
    connect(m_client, &store::PluginStoreClient::statusChanged, this, &PluginStoreController::statusChanged);
    connect(m_client, &store::PluginStoreClient::catalogLoaded, this, &PluginStoreController::setCatalog);
    connect(m_client, &store::PluginStoreClient::detailsLoaded, this, [this](const store::StorePluginDetails &details) {
        setDetails(StoreDetailsView::toMap(details, [this](const QUrl &url) { return m_client->resolveUrl(url); }));
    });
    connect(m_client, &store::PluginStoreClient::detailsFailed, this, [this](const QString &id, const QString &reason) {
        setDetails({{QStringLiteral("id"), id}, {QStringLiteral("error"), reason}});
    });
    connect(m_client, &store::PluginStoreClient::downloadProgress, this, &PluginStoreController::setProgress);
    connect(m_client, &store::PluginStoreClient::downloadFinished, this, &PluginStoreController::finishDownload);
    connect(m_client, &store::PluginStoreClient::downloadFailed, this, &PluginStoreController::downloadFailed);
}

void PluginStoreController::setCatalog(const store::StoreCatalog &catalog)
{
    m_catalog = catalog;
    emit pluginsChanged();
}

void PluginStoreController::setDetails(const QVariantMap &details)
{
    m_details = details;
    emit detailsChanged();
}

void PluginStoreController::setProgress(const QString &pluginId, qint64 received, qint64 total)
{
    m_downloads.insert(pluginId, QVariantMap{{QStringLiteral("received"), received}, {QStringLiteral("total"), total}});
    emit downloadsChanged();
}

// O arquivo baixado passa a ser nosso: some depois de instalar ou recusar.
void PluginStoreController::finishDownload(const QString &pluginId, const QString &filePath)
{
    m_downloads.remove(pluginId);
    emit downloadsChanged();
    const QString error = installDownloaded(pluginId, filePath);
    QFile::remove(filePath);
    if (!error.isEmpty())
        fail(error);
}

QString PluginStoreController::installDownloaded(const QString &pluginId, const QString &filePath)
{
    const store::StoreCatalogEntry *entry = m_catalog.find(pluginId);
    if (!entry)
        return tr("O plugin %1 saiu do catálogo da loja durante o download.").arg(pluginId);
    const auto package = m_installed->installation().open(filePath);
    const QString problem = StorePackageCheck::problem(package, *entry, m_installed->installation().verifier());
    if (!problem.isEmpty())
        return problem;
    return m_installed->install(package, plugin::packages::UnsignedPolicy::Refuse);
}

void PluginStoreController::downloadFailed(const QString &pluginId, const QString &reason)
{
    if (m_downloads.remove(pluginId) > 0)
        emit downloadsChanged();
    fail(reason);
}

bool PluginStoreController::fail(const QString &message)
{
    qCWarning(lcPlugins).noquote() << message;
    emit failed(message);
    return false;
}

} // namespace take

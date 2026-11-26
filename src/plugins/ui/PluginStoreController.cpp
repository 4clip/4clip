#include "PluginStoreController.h"

#include "ExternalPluginsController.h"
#include "Logging.h"
#include "PluginPackage.h"
#include "PluginStoreClient.h"
#include "StoreDetailsView.h"
#include "StoreListing.h"
#include "StorePackageCheck.h"

#include <QFile>
#include <QSettings>

#include <algorithm>

namespace fourclip {

using Status = store::PluginStoreClient::Status;

namespace {

const QString StoreUrlKey = QStringLiteral("plugins/storeUrl");

// "pt_BR" → "pt-BR" (Accept-Language).
QString languageTag(QString code)
{
    return code.replace(QLatin1Char('_'), QLatin1Char('-'));
}

} // namespace

PluginStoreController::PluginStoreController(const Dependencies &dependencies, QObject *parent)
    : QObject(parent)
    , m_settings(dependencies.settings)
    , m_defaultUrl(dependencies.defaultUrl)
    , m_installed(dependencies.installed)
    , m_client(new store::PluginStoreClient(dependencies.network, this))
{
    Q_ASSERT(m_settings && m_installed && dependencies.network);
    m_query.fourclipVersion = dependencies.fourclipVersion;
    m_query.platform = dependencies.platform;
    m_query.language = languageTag(dependencies.language);
    m_client->setQuery(m_query);
    if (!dependencies.downloadDirectory.isEmpty())
        m_client->setDownloadDirectory(dependencies.downloadDirectory);
    m_client->setBaseUrl(QUrl(url()));
    connectClient();
    connect(m_installed, &ExternalPluginsController::changed, this, &PluginStoreController::pluginsChanged);
}

PluginStoreController::~PluginStoreController()
{
    forgetAwaitingFile();
}

QString PluginStoreController::url() const
{
    // Sem a chave gravada vale a loja oficial; o operador que apagar o endereço fica sem loja.
    return m_settings->value(StoreUrlKey, m_defaultUrl).toString();
}

void PluginStoreController::setUrl(const QString &url)
{
    const QString trimmed = url.trimmed();
    if (trimmed == this->url())
        return;
    m_settings->setValue(StoreUrlKey, trimmed);
    cancelAll(); // um download da loja antiga não termina na nova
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
                                [this](const QString &id) { return m_installed->pendingVersion(id); },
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
        return fail(tr("%1 %2 não pode ser instalado nesta versão do 4clip.").arg(entry->name, entry->latest.version));
    if (m_downloads.contains(pluginId))
        return false;
    qCInfo(lcPlugins) << "Baixando da loja:" << pluginId << entry->latest.version;
    m_downloading.insert(pluginId, *entry);
    setProgress(pluginId, 0, entry->latest.size);
    m_client->downloadPackage(pluginId, entry->latest);
    return true;
}

void PluginStoreController::cancel(const QString &pluginId)
{
    m_client->cancelDownload(pluginId);
    m_downloading.remove(pluginId);
    if (m_downloads.remove(pluginId) > 0)
        emit downloadsChanged();
}

void PluginStoreController::setLanguage(const QString &code)
{
    const QString language = languageTag(code);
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

// O arquivo baixado passa a ser nosso: some depois de instalar ou recusar (ou, se espera a
// confirmação das permissões, quando outro chega no lugar dele ou o 4clip fecha).
void PluginStoreController::finishDownload(const QString &pluginId, const QString &filePath)
{
    m_downloads.remove(pluginId);
    emit downloadsChanged();
    const QString error = installDownloaded(pluginId, filePath);
    m_downloading.remove(pluginId);
    if (filePath != m_awaitingFile)
        removeDownloaded(filePath);
    if (!error.isEmpty())
        fail(error);
}

QString PluginStoreController::installDownloaded(const QString &pluginId, const QString &filePath)
{
    const auto started = m_downloading.constFind(pluginId);
    if (started == m_downloading.cend())
        return tr("O download de %1 foi cancelado.").arg(pluginId);
    const auto package = m_installed->installation().open(filePath);
    const QString problem = StorePackageCheck::problem(package, *started, m_installed->installation().verifier());
    if (!problem.isEmpty())
        return problem;
    if (asksNewPermissions(package)) {
        forgetAwaitingFile();
        m_awaitingFile = filePath;
        emit confirmationNeeded(QUrl::fromLocalFile(filePath));
        return {};
    }
    return m_installed->install(package, plugin::packages::UnsignedPolicy::Refuse);
}

// Uma atualização só entra sozinha com as mesmas permissões (ou menos) que a versão instalada.
bool PluginStoreController::asksNewPermissions(const plugin::packages::PluginPackage &package) const
{
    const QString id = package.manifest().id;
    if (m_installed->installedVersion(id).isEmpty())
        return false; // instalar pela primeira vez: o operador viu as permissões na página
    const QStringList granted = m_installed->installedPermissions(id);
    const QStringList asked = package.manifest().permissions;
    return std::any_of(asked.cbegin(), asked.cend(), [&](const QString &permission) {
        return !granted.contains(permission);
    });
}

void PluginStoreController::cancelAll()
{
    const QStringList ids = m_downloading.keys();
    for (const QString &id : ids)
        cancel(id);
}

void PluginStoreController::forgetAwaitingFile()
{
    if (!m_awaitingFile.isEmpty())
        removeDownloaded(m_awaitingFile);
    m_awaitingFile.clear();
}

void PluginStoreController::removeDownloaded(const QString &filePath)
{
    QFile file(filePath);
    if (!file.remove())
        qCWarning(lcPlugins) << "Pacote baixado não foi apagado:" << filePath << file.errorString();
}

void PluginStoreController::downloadFailed(const QString &pluginId, const QString &reason)
{
    m_downloading.remove(pluginId);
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

} // namespace fourclip

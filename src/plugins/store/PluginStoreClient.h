#pragma once

#include "StoreCatalog.h"
#include "StoreEndpoints.h"
#include "StorePluginDetails.h"

#include <QHash>
#include <QObject>
#include <QPointer>

#include <functional>

class QNetworkAccessManager;

namespace fourclip::store {

class PackageDownload;
class StoreReply;

// Conversa com a loja de plugins (docs/plugins/LOJA.md, "Contrato com o 4clip"): catálogo,
// detalhes de um plugin e download do pacote. Só leitura: não manda estatística nem
// telemetria (POST /api/v1/installs fica de fora). Qualquer falha ao buscar o catálogo vira
// o estado Unavailable com um motivo legível; o resto da interface continua funcionando.
//
// Os sinais de falha podem ser emitidos antes de a chamada voltar (ex.: loja não configurada).
class PluginStoreClient : public QObject
{
    Q_OBJECT

public:
    enum class Status { NotConfigured, Idle, Loading, Ready, Unavailable };
    Q_ENUM(Status)

    explicit PluginStoreClient(QNetworkAccessManager *network, QObject *parent = nullptr);
    ~PluginStoreClient() override;

    void setBaseUrl(const QUrl &base); // vazio = loja não configurada
    QUrl baseUrl() const { return m_endpoints.base(); }
    void setQuery(const StoreQuery &query) { m_query = query; }
    void setDownloadDirectory(const QString &directory) { m_downloadDirectory = directory; }

    Status status() const { return m_status; }
    QString unavailableReason() const { return m_unavailableReason; }
    // Url de ícone ou captura vinda da loja, resolvida; vazia se não for permitida.
    QUrl resolveUrl(const QUrl &url) const { return m_endpoints.resolve(url); }

    void fetchCatalog();
    void fetchDetails(const QString &pluginId);
    void downloadPackage(const QString &pluginId, const StoreRelease &release);
    void cancelDownload(const QString &pluginId);

signals:
    void statusChanged();
    void catalogLoaded(const fourclip::store::StoreCatalog &catalog);
    void detailsLoaded(const fourclip::store::StorePluginDetails &details);
    void detailsFailed(const QString &pluginId, const QString &reason);
    void downloadProgress(const QString &pluginId, qint64 received, qint64 total);
    void downloadFinished(const QString &pluginId, const QString &filePath);
    void downloadFailed(const QString &pluginId, const QString &reason);

private:
    using JsonHandler = std::function<void(const QString &failure, const QByteArray &body)>;

    QString configurationProblem() const;
    StoreReply *getJson(const QUrl &url, JsonHandler handler);
    void finishCatalog(const QString &failure, const QByteArray &body);
    void finishDetails(const QString &pluginId, const QString &failure, const QByteArray &body);
    void watchDownload(const QString &pluginId, PackageDownload *download);
    void setStatus(Status status, const QString &reason = {});

    QNetworkAccessManager *m_network;
    StoreEndpoints m_endpoints;
    StoreQuery m_query;
    QString m_downloadDirectory;
    Status m_status = Status::NotConfigured;
    QString m_unavailableReason;
    QPointer<StoreReply> m_catalogReply;
    QPointer<StoreReply> m_detailsReply;
    QHash<QString, QPointer<PackageDownload>> m_downloads;
};

} // namespace fourclip::store

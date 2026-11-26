#pragma once

#include "StoreCatalog.h"

#include <QHash>
#include <QObject>
#include <QUrl>
#include <QVariantList>
#include <QVariantMap>
#include <QtQml/qqmlregistration.h>

class QNetworkAccessManager;

namespace fourclip::plugin::packages {
class PluginPackage;
}
class QSettings;

namespace fourclip {

namespace store {
class PluginStoreClient;
}

class ExternalPluginsController;

// Loja de plugins (Configurações › Plugins › Loja), exposto ao QML como App.pluginStore.
// Guarda o endereço da loja (a oficial até o operador trocar; vazio = não configurada), mostra o catálogo mesclado com o que está
// instalado e instala ou atualiza da loja: download conferido (tamanho e sha256), assinatura
// obrigatória (StorePackageCheck) e instalação pelo ExternalPluginsController.
class PluginStoreController : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("Criado pelo App")

    Q_PROPERTY(QString url READ url WRITE setUrl NOTIFY urlChanged)
    // "notConfigured" | "idle" | "loading" | "ready" | "unavailable"
    Q_PROPERTY(QString status READ status NOTIFY statusChanged)
    Q_PROPERTY(QString unavailableReason READ unavailableReason NOTIFY statusChanged)
    // StoreListing::merge
    Q_PROPERTY(QVariantList plugins READ plugins NOTIFY pluginsChanged)
    // StoreDetailsView::toMap do último loadDetails; {id, error} se falhou; {id, loading} enquanto busca.
    Q_PROPERTY(QVariantMap details READ details NOTIFY detailsChanged)
    // Downloads em andamento: {id: {received, total}}.
    Q_PROPERTY(QVariantMap downloads READ downloads NOTIFY downloadsChanged)

public:
    struct Dependencies
    {
        QSettings *settings = nullptr;
        QNetworkAccessManager *network = nullptr;
        ExternalPluginsController *installed = nullptr;
        QString fourclipVersion;
        QString platform;          // PluginPlatform::current()
        QString downloadDirectory; // vazio: a pasta temporária do sistema
        QString language;          // idioma da interface ao abrir (Accept-Language desde o 1º pedido)
        QString defaultUrl;        // loja oficial, usada até o operador escolher outra (vazio: nenhuma)
    };

    explicit PluginStoreController(const Dependencies &dependencies, QObject *parent = nullptr);
    ~PluginStoreController() override;

    QString url() const;
    void setUrl(const QString &url);
    QString status() const;
    QString unavailableReason() const;
    QVariantList plugins() const;
    QVariantMap details() const { return m_details; }
    QVariantMap downloads() const { return m_downloads; }

    Q_INVOKABLE void refresh();
    Q_INVOKABLE void loadDetails(const QString &pluginId);
    // Instala ou atualiza para a última versão do catálogo. false se nem começou.
    Q_INVOKABLE bool install(const QString &pluginId);
    Q_INVOKABLE void cancel(const QString &pluginId);

    // Código do idioma da interface ("pt_BR"): a loja manda os textos nele.
    void setLanguage(const QString &code);

signals:
    void urlChanged();
    void statusChanged();
    void pluginsChanged();
    void detailsChanged();
    void downloadsChanged();
    void failed(const QString &message);
    // A atualização baixada pede permissões que a versão instalada não tinha: não instala
    // sozinha. O QML mostra o pacote (PluginInstallDialog) para o operador confirmar.
    void confirmationNeeded(const QUrl &file);

private:
    void connectClient();
    void setCatalog(const store::StoreCatalog &catalog);
    void setDetails(const QVariantMap &details);
    void setProgress(const QString &pluginId, qint64 received, qint64 total);
    void finishDownload(const QString &pluginId, const QString &filePath);
    QString installDownloaded(const QString &pluginId, const QString &filePath);
    bool asksNewPermissions(const plugin::packages::PluginPackage &package) const;
    void cancelAll();
    void forgetAwaitingFile();
    static void removeDownloaded(const QString &filePath);
    void downloadFailed(const QString &pluginId, const QString &reason);
    bool fail(const QString &message);

    QSettings *m_settings;
    QString m_defaultUrl;
    ExternalPluginsController *m_installed;
    store::PluginStoreClient *m_client;
    store::StoreQuery m_query;
    store::StoreCatalog m_catalog;
    QVariantMap m_details;
    QVariantMap m_downloads;
    // O que o catálogo anunciava quando cada download começou: o pacote é conferido contra isso,
    // não contra um catálogo que mudou no meio (idioma trocado, "Buscar de novo").
    QHash<QString, store::StoreCatalogEntry> m_downloading;
    QString m_awaitingFile; // pacote baixado esperando a confirmação das permissões
};

} // namespace fourclip

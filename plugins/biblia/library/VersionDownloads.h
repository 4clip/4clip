#pragma once

#include "BibleError.h"
#include "BibleTypes.h"
#include "DownloadedPackage.h"

#include <QHash>
#include <QList>
#include <QObject>
#include <QSet>
#include <QString>

#include <optional>

namespace take::biblia {

class BibleClient;
class BibleStore;
class LoadedVersions;

// Lista de versões do servidor e downloads, para a página de configurações e o seletor de
// versão. Sem internet, a lista continua a última gravada (catalogOffline()). Uma versão é
// "atualização disponível" quando o checksum da lista é diferente do que foi baixado. Ao terminar
// um download, a versão é recarregada em memória (LoadedVersions::forget + load).
// Client, store e versões carregadas não pertencem a esta classe e vivem mais que ela.
class VersionDownloads : public QObject
{
    Q_OBJECT

public:
    enum class State { Available, Downloading, Installed, UpdateAvailable, Failed };

    VersionDownloads(BibleClient *client, BibleStore *store, LoadedVersions *loaded, QObject *parent = nullptr);

    // Versões da lista do servidor, mais as baixadas que saíram dela (para poder removê-las).
    QList<VersionInfo> versions() const;
    State state(const QString &id) const;
    BibleError lastError(const QString &id) const { return m_errors.value(id, BibleError::None); }
    bool catalogOffline() const { return m_catalogOffline; }
    bool isRefreshing() const { return m_refreshing; }

    void refreshCatalog();
    // Um download por vez por id; os outros pedidos do mesmo id enquanto baixa são ignorados.
    void download(const QString &id);
    bool remove(const QString &id);

signals:
    void changed();

private:
    void finishDownload(const QString &id, const BibleResult<std::optional<DownloadedPackage>> &result);
    QString listedChecksum(const QString &id) const;

    BibleClient *m_client = nullptr;
    BibleStore *m_store = nullptr;
    LoadedVersions *m_loaded = nullptr;
    QSet<QString> m_downloading;
    QHash<QString, BibleError> m_errors;
    bool m_catalogOffline = false;
    bool m_refreshing = false;
};

} // namespace take::biblia

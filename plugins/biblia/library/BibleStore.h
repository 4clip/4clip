#pragma once

#include "BibleTypes.h"
#include "DownloadedPackage.h"
#include "JsonFile.h"

#include <QByteArray>
#include <QDateTime>
#include <QList>
#include <QString>

#include <optional>

namespace fourclip::biblia {

// Uma versão baixada neste computador.
struct InstalledVersion
{
    VersionInfo info; // `checksum` = o da lista do servidor quando foi baixada (ou o ETag)
    QString sha256;   // do arquivo do pacote, conferido a cada leitura
    qint64 bytes = 0;
    QDateTime installedAt;

    bool operator==(const InstalledVersion &) const = default;
};

// Versões da Bíblia em disco, dentro de `rootDir` (o plugin passa <storagePath>/library):
//
//   catalog.json          última lista de versões do servidor {versions, fetchedAt}
//   installed.json        versões baixadas {versions: [{id, name, …, checksum, sha256, bytes, installedAt}]}
//   packages/<id>.json    o pacote com os bytes exatos recebidos (gravado com QSaveFile)
//
// É a única classe que conhece esse formato. Ler um pacote confere o sha256 de novo: arquivo
// mexido ou truncado vira "não baixado" em vez de texto errado no ar: arquivo sumido ou com outro
// tamanho já tira a versão de installed(); o sha256 é conferido em packageBytes/readVerified.
class BibleStore
{
public:
    explicit BibleStore(QString rootDir);

    QString rootDir() const { return m_root; }

    QList<VersionInfo> catalog() const;
    bool saveCatalog(const QList<VersionInfo> &versions);

    // Só as versões cujo arquivo existe com o tamanho gravado (conferência barata; o sha256 é
    // conferido ao ler o pacote).
    QList<InstalledVersion> installed() const;
    std::optional<InstalledVersion> installedVersion(const QString &id) const;
    QString packagePath(const QString &id) const;
    // Bytes do pacote instalado, só se o sha256 bate com o guardado; senão std::nullopt (e log).
    std::optional<QByteArray> packageBytes(const QString &id) const;
    // Lê `path` e confere o sha256; sem estado, pode rodar fora da thread da interface.
    static std::optional<QByteArray> readVerified(const QString &path, const QString &sha256);

    // Grava o pacote e depois o índice. Se o índice falhar, o pacote anterior volta: a versão
    // instalada antes continua inteira. `listedChecksum` vazio usa o ETag do download.
    bool install(const DownloadedPackage &downloaded, const QString &listedChecksum);
    bool remove(const QString &id);

    qint64 diskUsageBytes() const;
    // Muda a cada gravação feita por este store.
    quint64 revision() const { return m_revision; }

private:
    plugincommon::JsonFile catalogFile() const;
    plugincommon::JsonFile installedFile() const;
    bool saveInstalled(const QList<InstalledVersion> &versions) const;
    bool hasPackageFile(const InstalledVersion &version) const;
    QList<InstalledVersion> indexEntries() const; // installed.json como está, sem conferir arquivos

    QString m_root;
    quint64 m_revision = 0;
};

} // namespace fourclip::biblia

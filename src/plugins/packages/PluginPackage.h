#pragma once

#include "PackageManifest.h"
#include "PluginPlatform.h"
#include "SignatureStatus.h"
#include "ZipEntry.h"

#include <QByteArray>
#include <QMap>
#include <QString>

#include <memory>
#include <optional>

namespace fourclip::plugin::packages {

class SignatureVerifier;
class ZipReader;

struct PackageOpenOptions
{
    QString platform = PluginPlatform::current();
    ZipLimits limits;
};

// Um arquivo .4clipplugin aberto e conferido: zip seguro, plugin.json válido, executável da
// plataforma presente, hash do conteúdo e estado da assinatura. Pacote com SIGNATURE que não
// confere tem isValid() == true (o arquivo está bem formado) mas signature().isInvalid(): quem
// instala recusa. Guarda o zip aberto para a extração (readFile confere de novo cada hash).
class PluginPackage
{
public:
    static constexpr qint64 MaxManifestSize = 1024 * 1024;
    static inline const QString ManifestFile = QStringLiteral("plugin.json");

    static PluginPackage open(const QString &path, const SignatureVerifier &verifier,
                              const PackageOpenOptions &options = {});

    PluginPackage(PluginPackage &&) noexcept;
    PluginPackage &operator=(PluginPackage &&) noexcept;
    ~PluginPackage();

    bool isValid() const { return m_error.isEmpty(); }
    QString errorString() const { return m_error; }
    const PackageManifest &manifest() const { return m_manifest; }
    QByteArray digest() const { return m_digest; } // 32 bytes
    SignatureStatus signature() const { return m_signature; }
    QString executablePath() const { return m_executable; } // relativo ao pacote
    // Arquivos instaláveis (cobertos pelo hash) → sha256; SIGNATURE vem à parte.
    QMap<QString, QByteArray> fileHashes() const { return m_fileHashes; }
    std::optional<QByteArray> signatureFile() const { return m_signatureFile; }
    // Lê de novo um arquivo do zip e confere com o hash da abertura (o arquivo pode ter mudado).
    std::optional<QByteArray> readFile(const QString &path) const;

private:
    explicit PluginPackage(const ZipLimits &limits);

    bool readEntries();
    bool readEntry(const ZipEntry &entry);
    bool readManifest(const QString &platform);
    bool fail(const QString &message);

    std::unique_ptr<ZipReader> m_reader;
    PackageManifest m_manifest;
    QByteArray m_manifestJson;
    QMap<QString, QByteArray> m_fileHashes;
    std::optional<QByteArray> m_signatureFile;
    QByteArray m_digest;
    SignatureStatus m_signature;
    QString m_executable;
    QString m_error;
};

} // namespace fourclip::plugin::packages

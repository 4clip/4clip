#pragma once

#include "Ed25519Signer.h"

#include <QByteArray>
#include <QMap>
#include <QString>
#include <QStringList>

#include <optional>

namespace fourclip::plugin::packages {

// Monta um .4clipplugin a partir dos arquivos do plugin: confere o plugin.json, marca os
// executáveis do manifesto como executáveis no zip, calcula o hash do conteúdo e, se houver
// chave, grava o SIGNATURE. Usado pela ferramenta fourclip-plugin-pack e pelos testes.
class PackageBuilder
{
public:
    struct Result
    {
        QByteArray package; // o zip pronto
        QString error;

        bool succeeded() const { return error.isEmpty(); }
    };

    void addFile(const QString &path, const QByteArray &data);
    // Acrescenta todos os arquivos da pasta (recursivo). Erro se houver link simbólico.
    QString addDirectory(const QString &directory);
    void setSigner(const Ed25519Signer &signer, const QString &keyId);

    Result build() const;

private:
    QString missingExecutable(const QStringList &executables) const;
    QByteArray signatureFor(const QByteArray &digest) const;

    QMap<QString, QByteArray> m_files;
    std::optional<Ed25519Signer> m_signer;
    QString m_keyId;
};

} // namespace fourclip::plugin::packages

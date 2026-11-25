#pragma once

#include "PackageInstaller.h"
#include "PluginPackage.h"

#include <QCoreApplication>
#include <QVariantMap>

namespace fourclip {

// Prévia de um pacote .4clipplugin para o diálogo de confirmação ("Instalar de arquivo…") e a
// regra única de quando ele pode ser instalado (vale também para a loja).
class PackagePreview
{
    Q_DECLARE_TR_FUNCTIONS(PackagePreview)

public:
    // O que já existe no 4clip para o id do pacote.
    struct Context
    {
        QString installedVersion; // vazio: não instalado
        plugin::packages::UnsignedPolicy unsignedPolicy = plugin::packages::UnsignedPolicy::Refuse;
        bool builtinWithSameId = false; // um plugin que vem com o 4clip já usa o id
    };

    // Motivo (traduzido) de não instalar; vazio se pode.
    static QString refusal(const plugin::packages::PluginPackage &package, const Context &context);
    // {valid, error, id, name, version, vendor, description, permissions: [{permission, text}],
    //  signature: "signed"|"unsigned"|"invalid", keyId, signatureReason, digest (hex),
    //  installedVersion, update, change: "install"|"update"|"downgrade", canInstall, refusal}
    static QVariantMap toMap(const plugin::packages::PluginPackage &package, const Context &context);

private:
    static QString signatureRefusal(const plugin::packages::PluginPackage &package, const Context &context);
    static QString signatureName(const plugin::packages::SignatureStatus &status);
    static QString changeName(const QString &installedVersion, const QString &version);
};

} // namespace fourclip

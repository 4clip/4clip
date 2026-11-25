#include "PackagePreview.h"

#include "PluginPermissions.h"
#include "PluginTypes.h"

#include <QVersionNumber>

namespace fourclip {

using namespace plugin::packages;

QString PackagePreview::refusal(const PluginPackage &package, const Context &context)
{
    if (!package.isValid())
        return package.errorString();
    const PackageManifest &manifest = package.manifest();
    if (context.builtinWithSameId)
        return tr("O 4clip já tem um plugin com o id %1.").arg(manifest.id);
    if (!manifest.supportsApi(plugin::ApiVersion))
        return tr("%1 %2 não funciona nesta versão do 4clip.").arg(manifest.name, manifest.version);
    if (context.installedVersion == manifest.version)
        return tr("A versão %1 de %2 já está instalada.").arg(manifest.version, manifest.name);
    return signatureRefusal(package, context);
}

QString PackagePreview::signatureRefusal(const PluginPackage &package, const Context &context)
{
    const SignatureStatus signature = package.signature();
    if (signature.isInvalid())
        return signature.reason; // já é a frase inteira (ver PackageInstaller::refusalFor)
    if (!signature.isSigned() && context.unsignedPolicy == UnsignedPolicy::Refuse)
        return tr("Pacote sem assinatura da loja. Ative a opção de desenvolvedor para instalar.");
    return {};
}

QVariantMap PackagePreview::toMap(const PluginPackage &package, const Context &context)
{
    const QString refused = refusal(package, context);
    QVariantMap map{{QStringLiteral("valid"), package.isValid()},
                    {QStringLiteral("error"), package.errorString()},
                    {QStringLiteral("canInstall"), refused.isEmpty()},
                    {QStringLiteral("refusal"), refused}};
    if (!package.isValid())
        return map;
    const PackageManifest &manifest = package.manifest();
    map.insert(QVariantMap{{QStringLiteral("id"), manifest.id},
                           {QStringLiteral("name"), manifest.name},
                           {QStringLiteral("version"), manifest.version},
                           {QStringLiteral("vendor"), manifest.vendor},
                           {QStringLiteral("description"), manifest.description},
                           {QStringLiteral("permissions"), PluginPermissions::describeAll(manifest.permissions)},
                           {QStringLiteral("signature"), signatureName(package.signature())},
                           {QStringLiteral("keyId"), package.signature().keyId},
                           {QStringLiteral("signatureReason"), package.signature().reason},
                           {QStringLiteral("digest"), QString::fromLatin1(package.digest().toHex())},
                           {QStringLiteral("installedVersion"), context.installedVersion},
                           {QStringLiteral("update"), !context.installedVersion.isEmpty()},
                           {QStringLiteral("change"), changeName(context.installedVersion, manifest.version)}});
    return map;
}

// "update" (mais nova que a instalada), "downgrade" (mais antiga) ou "install" (não instalado ou
// a mesma versão, que a recusa já explica).
QString PackagePreview::changeName(const QString &installedVersion, const QString &version)
{
    const QVersionNumber installed = QVersionNumber::fromString(installedVersion);
    const QVersionNumber offered = QVersionNumber::fromString(version);
    if (installedVersion.isEmpty() || offered == installed)
        return QStringLiteral("install");
    return offered < installed ? QStringLiteral("downgrade") : QStringLiteral("update");
}

QString PackagePreview::signatureName(const SignatureStatus &status)
{
    switch (status.state) {
    case SignatureStatus::State::Signed:
        return QStringLiteral("signed");
    case SignatureStatus::State::Invalid:
        return QStringLiteral("invalid");
    case SignatureStatus::State::Unsigned:
        break;
    }
    return QStringLiteral("unsigned");
}

} // namespace fourclip

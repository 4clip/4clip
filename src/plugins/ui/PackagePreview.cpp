#include "PackagePreview.h"

#include "PluginPermissions.h"
#include "PluginTypes.h"

namespace take {

using namespace plugin::packages;

QString PackagePreview::refusal(const PluginPackage &package, const Context &context)
{
    if (!package.isValid())
        return package.errorString();
    const PackageManifest &manifest = package.manifest();
    if (context.builtinWithSameId)
        return tr("O Take já tem um plugin com o id %1.").arg(manifest.id);
    if (!manifest.supportsApi(plugin::ApiVersion))
        return tr("%1 %2 não funciona nesta versão do Take.").arg(manifest.name, manifest.version);
    if (context.installedVersion == manifest.version)
        return tr("A versão %1 de %2 já está instalada.").arg(manifest.version, manifest.name);
    return signatureRefusal(package, context);
}

QString PackagePreview::signatureRefusal(const PluginPackage &package, const Context &context)
{
    const SignatureStatus signature = package.signature();
    if (signature.isInvalid())
        return tr("A assinatura do pacote não confere: %1").arg(signature.reason);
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
                           {QStringLiteral("update"), !context.installedVersion.isEmpty()}});
    return map;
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

} // namespace take

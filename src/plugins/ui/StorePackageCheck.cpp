#include "StorePackageCheck.h"

#include "SignatureVerifier.h"

namespace fourclip {

using namespace plugin::packages;

QString StorePackageCheck::problem(const PluginPackage &package, const store::StoreCatalogEntry &entry,
                                   const SignatureVerifier &verifier)
{
    if (!package.isValid())
        return package.errorString();
    if (package.manifest().id != entry.id || package.manifest().version != entry.latest.version)
        return tr("O pacote baixado não é o que a loja anunciou.");
    if (!package.signature().isSigned() || !catalogSignatureMatches(package, entry.latest, verifier))
        return tr("O pacote da loja não tem uma assinatura válida e não foi instalado.");
    return {};
}

bool StorePackageCheck::catalogSignatureMatches(const PluginPackage &package, const store::StoreRelease &release,
                                                const SignatureVerifier &verifier)
{
    const auto signature = QByteArray::fromBase64Encoding(release.signature.toLatin1(),
                                                          QByteArray::AbortOnBase64DecodingErrors);
    if (!signature)
        return false;
    const auto result = verifier.verify(package.signature().keyId, package.digest(), *signature);
    return result == SignatureVerifier::Result::Valid;
}

} // namespace fourclip

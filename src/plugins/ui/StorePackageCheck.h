#pragma once

#include "PluginPackage.h"
#include "StoreCatalog.h"

#include <QCoreApplication>

namespace fourclip {

// Um pacote baixado da loja só instala se for o anunciado (id e versão), estiver assinado pela
// loja (SIGNATURE com chave confiável) e a assinatura do catálogo conferir com o mesmo hash.
// Vale sempre, com ou sem a opção de desenvolvedor: a loja nunca entrega pacote sem assinatura.
class StorePackageCheck
{
    Q_DECLARE_TR_FUNCTIONS(StorePackageCheck)

public:
    // Motivo (traduzido) de recusar; vazio se o pacote pode seguir para a instalação.
    static QString problem(const plugin::packages::PluginPackage &package, const store::StoreCatalogEntry &entry,
                           const plugin::packages::SignatureVerifier &verifier);

private:
    static bool catalogSignatureMatches(const plugin::packages::PluginPackage &package,
                                        const store::StoreRelease &release,
                                        const plugin::packages::SignatureVerifier &verifier);
};

} // namespace fourclip

#pragma once

#include <QString>

namespace fourclip::plugin::packages {

// Regras dos nomes que viram pastas no disco (id do plugin e versão). Validar com elas antes de
// montar qualquer caminho garante que nenhum dado do pacote escape da raiz de instalação.
namespace PackageNames {

inline constexpr int MaxIdLength = 100;

// Domínio reverso em minúsculas: "br.com.meuhinario", "io.fourclip.exemplo".
bool isValidId(const QString &id);
// Semver simples "x.y.z" (sem pré-lançamento), números sem zero à esquerda.
bool isValidVersion(const QString &version);
// < 0, 0 ou > 0, como strcmp. Só para versões válidas.
int compareVersions(const QString &a, const QString &b);

} // namespace PackageNames

} // namespace fourclip::plugin::packages

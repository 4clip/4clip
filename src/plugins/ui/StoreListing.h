#pragma once

#include "StoreCatalog.h"

#include <QHash>
#include <QVariantList>

#include <functional>

namespace take {

// O catálogo da loja mesclado com o que está instalado, para a vitrine da tela de plugins.
namespace StoreListing {

enum class State {
    Available,    // não instalado e compatível
    Installed,    // instalado na última versão (ou numa mais nova)
    Update,       // instalado, e a loja tem uma versão mais nova compatível
    Recalled,     // a versão instalada foi recolhida pela loja
    Incompatible, // a última versão não funciona nesta versão do Take
};

State stateOf(const store::StoreCatalogEntry &entry, const QString &installedVersion);
// "available" | "installed" | "update" | "recalled" | "incompatible"
QString stateName(State state);
bool isCompatible(const store::StoreRelease &release);

struct Sources
{
    std::function<QString(const QString &pluginId)> installedVersion; // vazio: não instalado
    std::function<QUrl(const QUrl &)> resolveUrl;                     // ícones relativos à loja
};

// [{id, name, summary, icon, category, publisher, verified, version, size, releasedAt,
//   installedVersion, state}]
QVariantList merge(const store::StoreCatalog &catalog, const Sources &sources);

} // namespace StoreListing

} // namespace take

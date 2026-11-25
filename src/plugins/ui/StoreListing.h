#pragma once

#include "StoreCatalog.h"

#include <QHash>
#include <QVariantList>

#include <functional>

namespace fourclip {

// O catálogo da loja mesclado com o que está instalado, para a vitrine da tela de plugins.
namespace StoreListing {

enum class State {
    Available,    // não instalado e compatível
    Installed,    // instalado na última versão (ou numa mais nova)
    Pending,      // a última versão já foi baixada e entra quando o plugin sair do ar
    Update,       // instalado, e a loja tem uma versão mais nova compatível
    Recalled,     // a versão instalada foi recolhida pela loja
    Incompatible, // a última versão não funciona nesta versão do 4clip
};

// `pendingVersion`: versão já instalada esperando o plugin sair do ar (vazio: nenhuma).
State stateOf(const store::StoreCatalogEntry &entry, const QString &installedVersion,
              const QString &pendingVersion = {});
// "available" | "installed" | "pending" | "update" | "recalled" | "incompatible"
QString stateName(State state);
bool isCompatible(const store::StoreRelease &release);

struct Sources
{
    std::function<QString(const QString &pluginId)> installedVersion; // vazio: não instalado
    std::function<QString(const QString &pluginId)> pendingVersion;   // vazio: nenhuma esperando
    std::function<QUrl(const QUrl &)> resolveUrl;                     // ícones relativos à loja
};

// [{id, name, summary, icon, category, publisher, verified, version, size, releasedAt,
//   installedVersion, pendingVersion, state}]
QVariantList merge(const store::StoreCatalog &catalog, const Sources &sources);

} // namespace StoreListing

} // namespace fourclip

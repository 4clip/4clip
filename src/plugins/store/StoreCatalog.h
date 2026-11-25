#pragma once

#include "StoreResult.h"
#include "StoreTypes.h"

#include <QByteArray>
#include <QList>

namespace fourclip::store {

// Um plugin no catálogo, como o cartão da vitrine mostra.
struct StoreCatalogEntry
{
    QString id;       // "br.com.meuhinario" (o do manifesto)
    QString name;     // marca, sem tradução
    QString summary;  // uma frase, no idioma pedido
    QUrl icon;        // pode ser relativa ao endereço da loja
    QString category; // "letras-e-biblia", "placar", "avisos", "integracoes", "utilidades"
    StorePublisher publisher;
    StoreRelease latest;  // última versão para a plataforma e o canal pedidos
    QStringList recalled; // versões recolhidas: o 4clip avisa quem tem e oferece outra
};

// GET /api/v1/catalog?fourclip=<versão do 4clip>&platform=<plataforma>&channel=<canal>
//
// {
//   "generatedAt": "2026-11-18T12:00:00Z",
//   "plugins": [{
//     "id": "br.com.meuhinario", "name": "Meu Hinário", "summary": "…",
//     "icon": "/media/meuhinario/icon.png", "category": "letras-e-biblia",
//     "publisher": { "name": "Meu Hinário", "site": "https://…", "verified": true },
//     "latest": { "version": "1.0.0", "apiMin": 1, "apiMax": 1, "size": 2400000,
//                 "sha256": "<64 hex>", "url": "/packages/…fourclipplugin",
//                 "signature": "<base64>", "releasedAt": "2026-11-18T00:00:00Z" },
//     "recalled": ["0.9.0"]
//   }]
// }
//
// `publisher` também pode vir como texto (só o nome). Um item inválido (id fora do formato,
// `latest` incompleto, id repetido) é descartado com aviso no log; o catálogo continua.
struct StoreCatalog
{
    QDateTime generatedAt;
    QList<StoreCatalogEntry> plugins;

    static StoreResult<StoreCatalog> parse(const QByteArray &json);
    const StoreCatalogEntry *find(const QString &id) const;
};

} // namespace fourclip::store

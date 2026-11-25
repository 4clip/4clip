#pragma once

#include "StoreResult.h"
#include "StoreTypes.h"

#include <QByteArray>
#include <QList>

#include <optional>

namespace fourclip::store {

// Uma permissão do manifesto com a justificativa escrita pelo desenvolvedor e aprovada na
// revisão. O texto em linguagem simples ("Internet: só meuhinario.com.br") é do 4clip, que o
// traduz a partir de `permission`; a loja manda só o porquê.
struct StorePermission
{
    QString permission; // "network:meuhinario.com.br", "secrets", "storage", "localServer"
    QString reason;     // "Para buscar hinos e baixar seus hinários e configurações."
};

struct StoreVersion
{
    QString version;
    QDateTime releasedAt;
    QString channel; // "stable" | "beta"
    QString notes;
    bool recalled = false;
};

struct StoreScreenshot
{
    QUrl url; // pode ser relativa ao endereço da loja
    QString caption;
};

struct StoreUsageStep
{
    QString title; // "Adicione o input"
    QString text;
};

struct StoreCompatibility
{
    QString fourclipMin;          // "1.0.0": versão mínima do 4clip
    QStringList platforms;    // ["macos-arm64", "windows-x64"]: as que têm executável
    QStringList requirements; // ["Conta Meu Hinário gratuita"], no idioma pedido
};

// GET /api/v1/plugins/{id}?fourclip=<versão do 4clip>&platform=<plataforma>&channel=<canal>
// (cabeçalho Accept-Language com o idioma do 4clip; a loja responde no idioma que tiver)
//
// {
//   "id": "br.com.meuhinario",
//   "name": "Meu Hinário",
//   "summary": "Busque qualquer hino e mostre a letra no telão e na câmera ao mesmo tempo.",
//   "description": "Parágrafos em texto simples, separados por linha em branco.",
//   "icon": "/media/meuhinario/icon.png",
//   "category": "letras-e-biblia",
//   "publisher": { "name": "Meu Hinário", "site": "https://meuhinario.com.br", "verified": true },
//   "howTo": [{ "title": "Adicione o input", "text": "Adicionar input › Plugins › Hinário." }],
//   "permissions": [{ "permission": "network:meuhinario.com.br",
//                     "reason": "Para buscar hinos e baixar seus hinários e configurações." }],
//   "compatibility": { "fourclipMin": "1.0.0", "platforms": ["macos-arm64", "windows-x64"],
//                      "requirements": ["Conta Meu Hinário gratuita"] },
//   "screenshots": [{ "url": "/media/meuhinario/telao.png", "caption": "Telão: 4 linhas" }],
//   "versions": [{ "version": "1.0.0", "releasedAt": "2026-11-18T00:00:00Z",
//                  "channel": "stable", "notes": "Primeira versão.", "recalled": false }],
//   "latest": { …mesmo formato de `latest` no catálogo… }
// }
//
// Obrigatórios: `id` (domínio reverso) e `name`. `latest` é o pacote para a plataforma e o
// canal pedidos; ausente quando não há (plataforma sem executável): o 4clip mostra a página
// mas não oferece instalar. `versions` vem da mais nova para a mais antiga. Itens de lista
// incompletos (permissão sem `permission`, versão sem `version` válida) são descartados.
// Textos são simples (sem HTML nem Markdown).
struct StorePluginDetails
{
    QString id;
    QString name;
    QString summary;
    QString description;
    QUrl icon;
    QString category;
    StorePublisher publisher;
    QList<StoreUsageStep> howTo;
    QList<StorePermission> permissions;
    StoreCompatibility compatibility;
    QList<StoreScreenshot> screenshots;
    QList<StoreVersion> versions;
    std::optional<StoreRelease> latest;

    static StoreResult<StorePluginDetails> parse(const QByteArray &json);
};

} // namespace fourclip::store

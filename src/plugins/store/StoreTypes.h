#pragma once

#include <QDateTime>
#include <QString>
#include <QStringList>
#include <QUrl>

// Tipos de dados que a loja de plugins devolve (docs/plugins/LOJA.md, "Contrato com o 4clip").
// Só dados: quem decide o que fazer com eles é o controlador da loja.
namespace fourclip::store {

// Maior pacote que o 4clip aceita baixar, mesmo que a loja declare mais.
inline constexpr qint64 MaxPackageSize = qint64(256) * 1024 * 1024;

// Um pacote publicado para a plataforma e o canal pedidos. `url` pode ser relativa ao
// endereço da loja; `signature` é a assinatura ed25519 (base64) da loja sobre o hash do
// conteúdo, conferida na instalação (src/plugins/packages), não aqui.
struct StoreRelease
{
    QString version;  // "1.0.0"
    int apiMin = 0;   // faixa de plugin::ApiVersion aceita
    int apiMax = 0;
    qint64 size = 0;  // bytes do .4clipplugin
    QString sha256;   // hex minúsculo do arquivo inteiro
    QUrl url;
    QString signature;
    QDateTime releasedAt;
};

struct StorePublisher
{
    QString name;
    QUrl site;
    bool verified = false; // "Verificado pela loja"
};

// O que o 4clip diz à loja em toda consulta: o catálogo é estático por combinação.
struct StoreQuery
{
    QString fourclipVersion;                         // "1.4.0"
    QString platform;                            // "macos-arm64" (PluginPlatform::current())
    QString channel = QStringLiteral("stable");  // "stable" | "beta"
    QString language;                            // "pt-BR": textos da loja nesse idioma, se houver
};

} // namespace fourclip::store

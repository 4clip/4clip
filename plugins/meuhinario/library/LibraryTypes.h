#pragma once

#include "MeuHinarioTypes.h"

#include <QByteArray>
#include <QDateTime>
#include <QList>
#include <QString>

// Tipos que só a camada de rede e cache usa: respostas da API que não são domínio
// (conta, login por código, pacote de hinário, página de busca, imagem de fundo).
namespace fourclip::meuhinario {

// Usuário da conta. Nunca carrega o token: ele mora no Keychain, não no cache.
struct Account
{
    int id = 0;
    QString name;
    QString email;

    bool operator==(const Account &) const = default;
};

// Resposta de POST /api/v1/device-codes.
struct DeviceCode
{
    QString deviceCode;
    QString userCode;
    QString verificationUri;
    QString verificationUriComplete;
    int expiresInSeconds = 0;
    int intervalSeconds = 5;
};

// Token concedido quando o usuário aprova o código no navegador.
struct DeviceGrant
{
    QString token;
    QDateTime expiresAt;
    Account user;
};

// Uma consulta a POST /api/v1/device-codes/token.
struct DevicePoll
{
    enum class Status { Granted, Pending, SlowDown, Expired, Denied };

    Status status = Status::Pending;
    DeviceGrant grant; // só em Granted
};

// GET /api/v1/hymnals/{id}/package: hinário inteiro para uso offline.
struct HymnalPackage
{
    Hymnal hymnal;
    QDateTime updatedAt; // updated_at do hinário
    QList<Hymn> hymns;   // em ordem de repertório
    QString checksum;
    QDateTime generatedAt;

    bool operator==(const HymnalPackage &) const = default;
};

// Filtros de GET /api/v1/hymns.
struct HymnQuery
{
    QString text;
    int hymnalId = 0; // 0 = todos
    bool favoritesOnly = false;
    int page = 1;
};

// Uma página da busca paginada do Laravel.
struct HymnPage
{
    QList<Hymn> hymns;
    int currentPage = 1;
    int lastPage = 1;
};

// Imagem de fundo de uma configuração de apresentação, já com a extensão conferida.
struct BackgroundImage
{
    QByteArray bytes;
    QString extension; // "png", "jpg" ou "webp"
};

// Resposta sem corpo útil (DELETE /api/v1/tokens/current).
struct NoContent
{
};

} // namespace fourclip::meuhinario

#pragma once

#include "ApiPermissions.h"

#include <QDateTime>
#include <QString>
#include <QVariantMap>

namespace fourclip {

// Um token extra da API, de um aparelho ou programa (App mobile, Meu Hinário, Stream Deck), com
// as permissões dele. Só os metadados: o segredo fica no cofre do sistema (ApiTokenStorage),
// nunca aqui, no QSettings ou num log. O token principal não é um ApiClientToken: ele pode tudo
// e vive no ApiToken.
struct ApiClientToken
{
    QString id; // estável; chave no QSettings e no cofre
    QString name;
    ApiPermissions permissions;
    QDateTime createdAt;
    QDateTime lastUsedAt; // inválido: nunca usado

    bool operator==(const ApiClientToken &) const = default;

    // Chaves: name, permissions (lista de apiPermissionKey), createdAt, lastUsedAt (ISO 8601).
    QVariantMap toMap() const;
    static ApiClientToken fromMap(const QString &id, const QVariantMap &map);
};

// Quem uma conexão (ou um pedido HTTP) provou ser: o id do token. As permissões são lidas na
// hora de cada pedido, para que desmarcar uma coluna valha na mesma hora.
struct ApiGrant
{
    QString tokenId;
    QString tokenName; // vazio no principal: a tela mostra "Principal" no idioma atual

    bool isPrincipal() const;
};

// Id do token principal nas conexões e na tabela.
inline const QString ApiPrincipalTokenId = QStringLiteral("principal");

} // namespace fourclip

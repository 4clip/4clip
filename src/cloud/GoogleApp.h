#pragma once

#include "CloudMessage.h"

#include <QString>
#include <QUrl>

namespace fourclip {

// Endereços do Google usados pelo envio para o Drive. Injetáveis: os testes apontam tudo para
// servidores falsos em 127.0.0.1.
struct GoogleEndpoints
{
    QUrl authorization;
    QUrl token;
    QUrl revoke;
    QUrl api;    // .../drive/v3 (metadados, pastas)
    QUrl upload; // .../upload/drive/v3 (envio resumable)

    static GoogleEndpoints production();
};

// Identidade do 4clip como app desktop no Google (OAuth). Vem da opção de build
// FOURCLIP_GOOGLE_CLIENT_ID (e FOURCLIP_GOOGLE_CLIENT_SECRET, opcional) ou das variáveis de ambiente de
// mesmo nome, que vencem. O "segredo" de app desktop não é segredo de verdade (vai no binário):
// quem protege a conta é o PKCE.
struct GoogleAppCredentials
{
    QString clientId;
    QString clientSecret;

    bool isConfigured() const { return !clientId.isEmpty(); }
    // Por que o Google Drive não aparece ligado; vazio quando está configurado.
    CloudMessage problem() const;

    static GoogleAppCredentials fromBuild();
};

} // namespace fourclip

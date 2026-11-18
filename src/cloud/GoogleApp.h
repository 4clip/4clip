#pragma once

#include <QCoreApplication>
#include <QString>
#include <QUrl>

namespace take {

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

// Identidade do Take como app desktop no Google (OAuth). Vem da opção de build
// TAKE_GOOGLE_CLIENT_ID (e TAKE_GOOGLE_CLIENT_SECRET, opcional) ou das variáveis de ambiente de
// mesmo nome, que vencem. O "segredo" de app desktop não é segredo de verdade (vai no binário):
// quem protege a conta é o PKCE.
struct GoogleAppCredentials
{
    Q_DECLARE_TR_FUNCTIONS(GoogleAppCredentials)

public:
    QString clientId;
    QString clientSecret;

    bool isConfigured() const { return !clientId.isEmpty(); }
    // Por que o Google Drive não aparece ligado; vazio quando está configurado.
    QString problem() const;

    static GoogleAppCredentials fromBuild();
};

} // namespace take

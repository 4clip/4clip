#pragma once

#include <QString>

class QUrl;

namespace fourclip {

// Link `fourclip://signin?code=<código>` do botão "Abrir o 4clip" da conta: o código é de uso único
// e vence em minutos; o 4clip troca o código pelo token da conta (LicenseServer::redeemSignInLink).
// O link vem de fora: só passa um código hexadecimal de tamanho conhecido, nada mais é lido dele.
struct SignInLink
{
    static constexpr int MinCodeLength = 32;
    static constexpr int MaxCodeLength = 128;

    bool recognized = false; // é um fourclip://signin
    QString code;            // vazio se faltou ou não tem a forma esperada

    static SignInLink parse(const QUrl &url);
};

} // namespace fourclip

#pragma once

#include <QByteArray>
#include <QString>

namespace fourclip {

// A autenticação do obs-websocket 5: o servidor manda salt e challenge no Hello e o cliente
// responde com base64(sha256(base64(sha256(senha + salt)) + challenge)). A senha nunca passa
// pela rede. No 4clip a senha é o token principal ou um token de aparelho.
class ObsWsAuth
{
public:
    static constexpr int RandomBytes = 32;

    // 32 bytes aleatórios do sistema em base64: um salt (por servidor) ou challenge (por conexão).
    static QString randomText();
    // base64(sha256(senha + salt))
    static QByteArray secret(const QString &password, const QString &salt);
    // base64(sha256(secret + challenge)): o "authentication" que o cliente manda no Identify.
    static QByteArray response(const QByteArray &secret, const QString &challenge);
    // A resposta esperada para esta senha.
    static QByteArray expected(const QString &password, const QString &salt, const QString &challenge);
};

} // namespace fourclip

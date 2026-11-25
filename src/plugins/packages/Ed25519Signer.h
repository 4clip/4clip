#pragma once

#include <QByteArray>

#include <optional>

namespace fourclip::plugin::packages {

// Par de chaves ed25519 cru (32 bytes cada). A loja guarda a privada; o 4clip só vê a pública.
struct Ed25519KeyPair
{
    QByteArray privateKey;
    QByteArray publicKey;

    static std::optional<Ed25519KeyPair> generate();
};

// Assina com uma chave privada ed25519 crua. Usado pela ferramenta fourclip-plugin-pack (pacotes de
// desenvolvimento e, um dia, a loja) e pelos testes; o 4clip em si nunca assina nada.
class Ed25519Signer
{
public:
    explicit Ed25519Signer(const QByteArray &privateKey);

    bool isValid() const { return !m_publicKey.isEmpty(); }
    QByteArray publicKey() const { return m_publicKey; }
    // 64 bytes; vazio se a chave for inválida.
    QByteArray sign(const QByteArray &message) const;

private:
    QByteArray m_privateKey;
    QByteArray m_publicKey;
};

} // namespace fourclip::plugin::packages

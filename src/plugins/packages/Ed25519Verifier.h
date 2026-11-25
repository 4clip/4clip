#pragma once

#include "SignatureVerifier.h"
#include "TrustedKeys.h"

namespace fourclip::plugin::packages {

// Confere assinaturas ed25519 com as chaves confiáveis (OpenSSL, EVP_PKEY_ED25519).
class Ed25519Verifier : public SignatureVerifier
{
public:
    explicit Ed25519Verifier(TrustedKeys keys);

    Result verify(const QString &keyId, const QByteArray &message, const QByteArray &signature) const override;
    // Confere com uma chave pública crua de 32 bytes, sem lista.
    static bool verifyWith(const QByteArray &publicKey, const QByteArray &message, const QByteArray &signature);

private:
    TrustedKeys m_keys;
};

} // namespace fourclip::plugin::packages

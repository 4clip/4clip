#include "Ed25519Verifier.h"

#include "OpenSslHandles.h"

#include <QByteArray>

#include <utility>

namespace fourclip::plugin::packages {

Ed25519Verifier::Ed25519Verifier(TrustedKeys keys)
    : m_keys(std::move(keys))
{
}

SignatureVerifier::Result Ed25519Verifier::verify(const QString &keyId, const QByteArray &message,
                                                  const QByteArray &signature) const
{
    const std::optional<QByteArray> publicKey = m_keys.publicKey(keyId);
    if (!publicKey)
        return Result::UnknownKey;
    return verifyWith(*publicKey, message, signature) ? Result::Valid : Result::BadSignature;
}

bool Ed25519Verifier::verifyWith(const QByteArray &publicKey, const QByteArray &message,
                                 const QByteArray &signature)
{
    if (publicKey.size() != TrustedKeys::PublicKeySize)
        return false;
    const OpenSsl::Key key(EVP_PKEY_new_raw_public_key(EVP_PKEY_ED25519, nullptr, OpenSsl::bytes(publicKey),
                                                       static_cast<size_t>(publicKey.size())));
    const OpenSsl::DigestContext context(EVP_MD_CTX_new());
    if (!key || !context || EVP_DigestVerifyInit(context.get(), nullptr, nullptr, nullptr, key.get()) != 1)
        return false;
    return EVP_DigestVerify(context.get(), OpenSsl::bytes(signature), static_cast<size_t>(signature.size()),
                            OpenSsl::bytes(message), static_cast<size_t>(message.size()))
        == 1;
}

} // namespace fourclip::plugin::packages

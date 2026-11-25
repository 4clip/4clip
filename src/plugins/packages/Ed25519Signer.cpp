#include "Ed25519Signer.h"

#include "OpenSslHandles.h"

namespace fourclip::plugin::packages {

namespace {

constexpr size_t KeySize = 32;
constexpr size_t SignatureSize = 64;

QByteArray rawKey(EVP_PKEY *key, int (*get)(const EVP_PKEY *, unsigned char *, size_t *))
{
    QByteArray out(KeySize, Qt::Uninitialized);
    size_t length = KeySize;
    if (get(key, reinterpret_cast<unsigned char *>(out.data()), &length) != 1 || length != KeySize)
        return {};
    return out;
}

OpenSsl::Key privateKeyFrom(const QByteArray &raw)
{
    if (raw.size() != static_cast<qsizetype>(KeySize))
        return nullptr;
    return OpenSsl::Key(EVP_PKEY_new_raw_private_key(EVP_PKEY_ED25519, nullptr, OpenSsl::bytes(raw), KeySize));
}

} // namespace

std::optional<Ed25519KeyPair> Ed25519KeyPair::generate()
{
    const OpenSsl::Key key(EVP_PKEY_Q_keygen(nullptr, nullptr, "ED25519"));
    if (!key)
        return std::nullopt;
    Ed25519KeyPair pair {rawKey(key.get(), EVP_PKEY_get_raw_private_key),
                         rawKey(key.get(), EVP_PKEY_get_raw_public_key)};
    if (pair.privateKey.isEmpty() || pair.publicKey.isEmpty())
        return std::nullopt;
    return pair;
}

Ed25519Signer::Ed25519Signer(const QByteArray &privateKey)
    : m_privateKey(privateKey)
{
    const OpenSsl::Key key = privateKeyFrom(privateKey);
    if (key)
        m_publicKey = rawKey(key.get(), EVP_PKEY_get_raw_public_key);
}

QByteArray Ed25519Signer::sign(const QByteArray &message) const
{
    const OpenSsl::Key key = privateKeyFrom(m_privateKey);
    const OpenSsl::DigestContext context(EVP_MD_CTX_new());
    if (!key || !context || EVP_DigestSignInit(context.get(), nullptr, nullptr, nullptr, key.get()) != 1)
        return {};
    QByteArray signature(SignatureSize, Qt::Uninitialized);
    size_t length = SignatureSize;
    if (EVP_DigestSign(context.get(), reinterpret_cast<unsigned char *>(signature.data()), &length,
                       OpenSsl::bytes(message), static_cast<size_t>(message.size()))
            != 1
        || length != SignatureSize)
        return {};
    return signature;
}

} // namespace fourclip::plugin::packages

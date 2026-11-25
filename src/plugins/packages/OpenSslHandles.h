#pragma once

#include <QByteArray>

#include <openssl/evp.h>

#include <memory>

// Donos RAII das estruturas da OpenSSL usadas pelo ed25519 (uso interno dos pacotes).
namespace fourclip::plugin::packages::OpenSsl {

struct KeyDeleter
{
    void operator()(EVP_PKEY *key) const { EVP_PKEY_free(key); }
};

struct ContextDeleter
{
    void operator()(EVP_MD_CTX *context) const { EVP_MD_CTX_free(context); }
};

using Key = std::unique_ptr<EVP_PKEY, KeyDeleter>;
using DigestContext = std::unique_ptr<EVP_MD_CTX, ContextDeleter>;

inline const unsigned char *bytes(const QByteArray &data)
{
    return reinterpret_cast<const unsigned char *>(data.constData());
}

} // namespace fourclip::plugin::packages::OpenSsl

#include "UpdateFeedSignature.h"

#include "Ed25519Verifier.h"
#include "PackageSignature.h"

#include <QCryptographicHash>

namespace fourclip::UpdateFeedSignature {

using plugin::packages::Ed25519Verifier;
using plugin::packages::PackageSignature;
using plugin::packages::SignatureVerifier;
using plugin::packages::TrustedKeys;

namespace {

constexpr qsizetype KeyIdBytes = 8;

} // namespace

Result verify(const QByteArray &feed, const QByteArray &signatureJson, const TrustedKeys &keys)
{
    const std::optional<PackageSignature> signature = PackageSignature::parse(signatureJson);
    if (!signature)
        return Result::Malformed;
    switch (Ed25519Verifier(keys).verify(signature->keyId, feed, signature->signature)) {
    case SignatureVerifier::Result::Valid:
        return Result::Valid;
    case SignatureVerifier::Result::UnknownKey:
        return Result::UnknownKey;
    case SignatureVerifier::Result::BadSignature:
        break;
    }
    return Result::BadSignature;
}

QString keyIdFor(const QByteArray &publicKey)
{
    const QByteArray digest = QCryptographicHash::hash(publicKey, QCryptographicHash::Sha256);
    return QString::fromLatin1(digest.left(KeyIdBytes).toHex());
}

TrustedKeys trustedKeysFrom(const QList<QByteArray> &publicKeysBase64)
{
    TrustedKeys keys;
    for (const QByteArray &base64 : publicKeysBase64)
        keys.add(keyIdFor(QByteArray::fromBase64(base64)), base64);
    return keys;
}

} // namespace fourclip::UpdateFeedSignature

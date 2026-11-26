#pragma once

#include "TrustedKeys.h"

#include <QByteArray>
#include <QString>

namespace fourclip::UpdateFeedSignature {

// O 4clip-update.json.sig: { "algorithm": "ed25519", "keyId": "<id>", "signature": "<base64>" }
// (o mesmo formato do SIGNATURE dos plugins), assinatura Ed25519 sobre os bytes exatos do
// 4clip-update.json. A chave privada só existe no secret FOURCLIP_UPDATE_SIGNING_KEY do GitHub; o
// 4clip leva as públicas (UpdateKeys.cpp).
enum class Result { Valid, Malformed, UnknownKey, BadSignature };

Result verify(const QByteArray &feed, const QByteArray &signatureJson,
              const plugin::packages::TrustedKeys &keys);

// Id de uma chave pública crua (32 bytes): os 8 primeiros bytes do SHA-256, em hex. A pipeline
// calcula o mesmo, então id e chave nunca ficam desencontrados.
QString keyIdFor(const QByteArray &publicKey);

// Chaves embutidas (base64 dos 32 bytes crus) com os ids calculados. Inválida é ignorada.
plugin::packages::TrustedKeys trustedKeysFrom(const QList<QByteArray> &publicKeysBase64);

} // namespace fourclip::UpdateFeedSignature

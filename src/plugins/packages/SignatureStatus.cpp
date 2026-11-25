#include "SignatureStatus.h"

#include "PackageSignature.h"
#include "PackageText.h"
#include "SignatureVerifier.h"

namespace fourclip::plugin::packages {

SignatureStatus SignatureStatus::check(const std::optional<QByteArray> &signatureFile, const QByteArray &digest,
                                       const SignatureVerifier &verifier)
{
    if (!signatureFile)
        return {State::Unsigned, {}, {}};
    const std::optional<PackageSignature> parsed = PackageSignature::parse(*signatureFile);
    if (!parsed)
        return {State::Invalid, {}, PackageText::tr("A assinatura do pacote está mal formada.")};
    switch (verifier.verify(parsed->keyId, digest, parsed->signature)) {
    case SignatureVerifier::Result::Valid:
        return {State::Signed, parsed->keyId, {}};
    case SignatureVerifier::Result::UnknownKey:
        return {State::Invalid, parsed->keyId,
                PackageText::tr("O pacote foi assinado com uma chave que o 4clip não conhece.")};
    case SignatureVerifier::Result::BadSignature:
        break;
    }
    return {State::Invalid, parsed->keyId,
            PackageText::tr("A assinatura não confere: o pacote foi alterado depois de assinado.")};
}

} // namespace fourclip::plugin::packages

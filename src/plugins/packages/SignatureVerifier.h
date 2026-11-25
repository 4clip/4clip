#pragma once

#include <QByteArray>
#include <QString>

namespace fourclip::plugin::packages {

// Confere a assinatura de um pacote. Interface para que instalação e carregamento possam ser
// testados com chaves geradas no próprio teste (ou com um verificador falso).
class SignatureVerifier
{
public:
    enum class Result { Valid, UnknownKey, BadSignature };

    virtual ~SignatureVerifier() = default;
    virtual Result verify(const QString &keyId, const QByteArray &message, const QByteArray &signature) const = 0;
};

} // namespace fourclip::plugin::packages

#pragma once

#include <QByteArray>
#include <QString>

#include <optional>

namespace fourclip::plugin::packages {

class SignatureVerifier;

// Estado da assinatura da loja em um pacote ou numa instalação.
struct SignatureStatus
{
    enum class State { Signed, Unsigned, Invalid };

    State state = State::Unsigned;
    QString keyId;  // quando Signed (e, se der para ler, quando Invalid)
    QString reason; // quando Invalid (traduzido)

    bool isSigned() const { return state == State::Signed; }
    bool isInvalid() const { return state == State::Invalid; }

    // Confere o conteúdo do arquivo SIGNATURE (nullopt: o pacote não tem) contra o hash do
    // conteúdo. A mesma regra vale ao abrir o pacote e ao carregar a pasta instalada.
    static SignatureStatus check(const std::optional<QByteArray> &signatureFile, const QByteArray &digest,
                                 const SignatureVerifier &verifier);
};

} // namespace fourclip::plugin::packages

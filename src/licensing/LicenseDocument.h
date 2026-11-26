#pragma once

#include <QByteArray>
#include <QDateTime>
#include <QString>

#include <optional>

namespace fourclip {

class LicenseKeys;

// Licença assinada pelo servidor (4clip-conta, LicenseIssuer): base64url(JSON) "." base64url(assinatura
// Ed25519 dos bytes do JSON). Só existe depois de conferida: assinatura, versão e campos.
struct LicenseDocument
{
    // O que a conta pode fazer, como o servidor calculou ao assinar.
    enum class Access { Trial, Active, Grace, Cancelled, Expired };

    static constexpr int FormatVersion = 1;

    QString keyId;
    QString account;
    QString machine; // hash do computador (MachineIdentity)
    QString plan;    // "monthly", "annual" ou vazio
    Access access = Access::Expired;
    QDateTime until;  // fim do direito (teste, período pago, carência); inválido se não houver
    bool renews = false;
    QDateTime issuedAt;
    QDateTime expiresAt; // até quando vale sem falar com o servidor

    static std::optional<LicenseDocument> verify(const QByteArray &token, const LicenseKeys &keys);
};

} // namespace fourclip

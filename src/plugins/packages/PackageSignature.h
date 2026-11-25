#pragma once

#include <QByteArray>
#include <QString>

#include <optional>

namespace fourclip::plugin::packages {

// Conteúdo do arquivo SIGNATURE de um pacote:
//     { "algorithm": "ed25519", "keyId": "loja-2026", "signature": "<base64>" }
// A assinatura é da loja sobre os 32 bytes do hash do conteúdo (PackageDigest).
struct PackageSignature
{
    static constexpr QLatin1StringView Algorithm {"ed25519"};
    static constexpr qsizetype SignatureSize = 64; // ed25519
    static constexpr qsizetype MaxFileSize = 4096;

    QString keyId;
    QByteArray signature; // 64 bytes crus

    // nullopt se não for JSON, se o algoritmo não for ed25519 ou se faltar algum campo.
    static std::optional<PackageSignature> parse(const QByteArray &json);
    QByteArray toJson() const;
};

} // namespace fourclip::plugin::packages

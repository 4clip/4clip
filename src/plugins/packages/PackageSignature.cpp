#include "PackageSignature.h"

#include <QJsonDocument>
#include <QJsonObject>

namespace fourclip::plugin::packages {

namespace {

const QString AlgorithmKey = QStringLiteral("algorithm");
const QString KeyIdKey = QStringLiteral("keyId");
const QString SignatureKey = QStringLiteral("signature");

} // namespace

std::optional<PackageSignature> PackageSignature::parse(const QByteArray &json)
{
    if (json.size() > MaxFileSize)
        return std::nullopt;
    const QJsonObject root = QJsonDocument::fromJson(json).object();
    const auto decoded = QByteArray::fromBase64Encoding(root.value(SignatureKey).toString().toLatin1(),
                                                        QByteArray::AbortOnBase64DecodingErrors);
    PackageSignature result {root.value(KeyIdKey).toString(), decoded.decoded};
    if (root.value(AlgorithmKey).toString() != Algorithm || result.keyId.isEmpty() || !decoded
        || result.signature.size() != SignatureSize)
        return std::nullopt;
    return result;
}

QByteArray PackageSignature::toJson() const
{
    const QJsonObject root {{AlgorithmKey, QString(Algorithm)},
                            {KeyIdKey, keyId},
                            {SignatureKey, QString::fromLatin1(signature.toBase64())}};
    return QJsonDocument(root).toJson(QJsonDocument::Indented);
}

} // namespace fourclip::plugin::packages

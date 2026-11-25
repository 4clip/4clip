#include "TrustedKeys.h"

#include <QStringList>

namespace fourclip::plugin::packages {

bool TrustedKeys::add(const QString &keyId, const QByteArray &publicKeyBase64)
{
    const auto decoded = QByteArray::fromBase64Encoding(publicKeyBase64.trimmed(),
                                                        QByteArray::AbortOnBase64DecodingErrors);
    if (keyId.trimmed().isEmpty() || !decoded || decoded.decoded.size() != PublicKeySize || publicKey(keyId))
        return false;
    m_keys.append({keyId, decoded.decoded});
    return true;
}

std::optional<QByteArray> TrustedKeys::publicKey(const QString &keyId) const
{
    for (const Key &key : m_keys) {
        if (key.id == keyId)
            return key.publicKey;
    }
    return std::nullopt;
}

QStringList TrustedKeys::keyIds() const
{
    QStringList ids;
    for (const Key &key : m_keys)
        ids.append(key.id);
    return ids;
}

} // namespace fourclip::plugin::packages

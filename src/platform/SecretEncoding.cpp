#include "SecretEncoding.h"

namespace fourclip::SecretEncoding {

QString targetName(const QString &service, const QString &key)
{
    return service + QLatin1Char('/') + key;
}

QString label(const QString &service, const QString &key)
{
    return service + QStringLiteral(": ") + key;
}

std::optional<QByteArray> encode(const QString &value, qsizetype maxBytes)
{
    QByteArray bytes = value.toUtf8();
    if (bytes.size() > maxBytes)
        return std::nullopt;
    return bytes;
}

QString decode(const void *bytes, qsizetype size)
{
    if (!bytes || size <= 0)
        return {};
    return QString::fromUtf8(static_cast<const char *>(bytes), size);
}

} // namespace fourclip::SecretEncoding

#include "LicenseKeys.h"

namespace fourclip {

namespace {

constexpr qsizetype PublicKeySize = 32;

} // namespace

LicenseKeys LicenseKeys::builtIn()
{
#ifdef FOURCLIP_LICENSE_PUBLIC_KEYS
    return parse(QStringLiteral(FOURCLIP_LICENSE_PUBLIC_KEYS));
#else
    return {};
#endif
}

LicenseKeys LicenseKeys::parse(const QString &spec)
{
    LicenseKeys keys;
    const QStringList entries = spec.split(QLatin1Char(';'), Qt::SkipEmptyParts);
    for (const QString &entry : entries) {
        const qsizetype equals = entry.indexOf(QLatin1Char('='));
        if (equals <= 0)
            continue;
        const QByteArray key = QByteArray::fromBase64(entry.mid(equals + 1).trimmed().toLatin1());
        if (key.size() == PublicKeySize)
            keys.add(entry.left(equals).trimmed(), key);
    }
    return keys;
}

} // namespace fourclip

#include "ObsWsAuth.h"

#include <QCryptographicHash>
#include <QRandomGenerator>

namespace fourclip {

QString ObsWsAuth::randomText()
{
    QByteArray bytes(RandomBytes, Qt::Uninitialized);
    QRandomGenerator::system()->fillRange(reinterpret_cast<quint32 *>(bytes.data()), RandomBytes / int(sizeof(quint32)));
    return QString::fromLatin1(bytes.toBase64());
}

QByteArray ObsWsAuth::secret(const QString &password, const QString &salt)
{
    return QCryptographicHash::hash((password + salt).toUtf8(), QCryptographicHash::Sha256).toBase64();
}

QByteArray ObsWsAuth::response(const QByteArray &secret, const QString &challenge)
{
    return QCryptographicHash::hash(secret + challenge.toUtf8(), QCryptographicHash::Sha256).toBase64();
}

QByteArray ObsWsAuth::expected(const QString &password, const QString &salt, const QString &challenge)
{
    return response(secret(password, salt), challenge);
}

} // namespace fourclip

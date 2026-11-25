#include "FileLicenseStorage.h"

#include "Logging.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSaveFile>

namespace fourclip {

FileLicenseStorage::FileLicenseStorage(QString path) : m_path(std::move(path)) {}

StoredLicense FileLicenseStorage::load() const
{
    QFile file(m_path);
    if (!file.open(QIODevice::ReadOnly))
        return {};
    const QJsonObject json = QJsonDocument::fromJson(file.readAll()).object();
    return {json.value(QLatin1String("license")).toString().toLatin1(),
            QDateTime::fromString(json.value(QLatin1String("high_water")).toString(), Qt::ISODate),
            json.value(QLatin1String("account_email")).toString(),
            json.value(QLatin1String("subscription_url")).toString()};
}

void FileLicenseStorage::save(const StoredLicense &license)
{
    QDir().mkpath(QFileInfo(m_path).absolutePath());
    QSaveFile file(m_path);
    const QJsonObject json{{QStringLiteral("license"), QString::fromLatin1(license.token)},
                           {QStringLiteral("high_water"), license.highWater.toUTC().toString(Qt::ISODate)},
                           {QStringLiteral("account_email"), license.accountEmail},
                           {QStringLiteral("subscription_url"), license.subscriptionUrl}};
    if (!file.open(QIODevice::WriteOnly) || file.write(QJsonDocument(json).toJson()) < 0 || !file.commit())
        qCWarning(lcLicense) << "Não deu para gravar a licença em" << m_path;
}

void FileLicenseStorage::clear()
{
    QFile::remove(m_path);
}

} // namespace fourclip

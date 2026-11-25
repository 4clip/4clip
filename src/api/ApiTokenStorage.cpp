#include "ApiTokenStorage.h"

#include "Logging.h"
#include "SecretStore.h"

#include <QSettings>

#include <algorithm>

namespace fourclip {

namespace {

const QString TokensGroup = QStringLiteral("api/tokens");

} // namespace

ApiTokenStorage::ApiTokenStorage(QSettings *settings, SecretStore *secrets)
    : m_settings(settings)
    , m_secrets(secrets)
{
    Q_ASSERT(settings && secrets);
}

// Na ordem de criação (a da tabela).
QList<ApiTokenStorage::Stored> ApiTokenStorage::load() const
{
    QList<Stored> result;
    m_settings->beginGroup(TokensGroup);
    const QStringList ids = m_settings->childGroups();
    m_settings->endGroup();
    for (const QString &id : ids) {
        QVariantMap map;
        m_settings->beginGroup(group(id));
        for (const QString &key : m_settings->childKeys())
            map.insert(key, m_settings->value(key));
        m_settings->endGroup();
        const SecretStore::Lookup found = m_secrets->lookup(secretKey(id));
        if (found.status != SecretStore::Lookup::Status::Found)
            qCWarning(lcApi) << "Token extra da API sem segredo legível no cofre:" << id;
        result.append({ApiClientToken::fromMap(id, map), found.value});
    }
    std::stable_sort(result.begin(), result.end(),
                     [](const Stored &a, const Stored &b) { return a.token.createdAt < b.token.createdAt; });
    return result;
}

bool ApiTokenStorage::add(const ApiClientToken &token, const QString &secret)
{
    if (!m_secrets->write(secretKey(token.id), secret)) {
        qCWarning(lcApi) << "Não foi possível guardar o token extra da API no cofre do sistema";
        return false;
    }
    save(token);
    return true;
}

void ApiTokenStorage::save(const ApiClientToken &token)
{
    const QVariantMap map = token.toMap();
    for (auto it = map.cbegin(); it != map.cend(); ++it)
        m_settings->setValue(group(token.id) + QLatin1Char('/') + it.key(), it.value());
}

void ApiTokenStorage::remove(const QString &id)
{
    m_settings->remove(group(id));
    m_secrets->remove(secretKey(id));
}

QString ApiTokenStorage::secret(const QString &id) const
{
    const SecretStore::Lookup found = m_secrets->lookup(secretKey(id));
    return found.status == SecretStore::Lookup::Status::Found ? found.value : QString();
}

QString ApiTokenStorage::secretKey(const QString &id)
{
    return TokensGroup + QLatin1Char('/') + id;
}

QString ApiTokenStorage::group(const QString &id)
{
    return TokensGroup + QLatin1Char('/') + id;
}

} // namespace fourclip

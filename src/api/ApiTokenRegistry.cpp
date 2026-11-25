#include "ApiTokenRegistry.h"

#include "ApiToken.h"
#include "ApiTokenModel.h"
#include "Logging.h"

#include <QUuid>

namespace fourclip {

ApiTokenRegistry::ApiTokenRegistry(Parts parts, QObject *parent)
    : QObject(parent)
    , m_principal(parts.principal)
    , m_storage(parts.settings, parts.secrets)
    , m_clock(std::move(parts.clock))
    , m_model(new ApiTokenModel(this))
{
    Q_ASSERT(parts.principal);
    for (const ApiTokenStorage::Stored &stored : m_storage.load()) {
        const QByteArray digest = stored.secret.isEmpty() ? QByteArray() : ApiToken::digest(stored.secret);
        m_entries.append({stored.token, digest, {}});
        m_model->append({stored.token, ApiToken::mask(stored.secret)});
    }
}

QStringList ApiTokenRegistry::permissionKeys()
{
    return apiPermissionKeys(allApiPermissions());
}

QList<ApiClientToken> ApiTokenRegistry::tokens() const
{
    QList<ApiClientToken> result;
    for (const Entry &entry : m_entries)
        result.append(entry.token);
    return result;
}

std::optional<ApiGrant> ApiTokenRegistry::authenticate(const QString &candidate) const
{
    const QByteArray given = ApiToken::digest(candidate);
    const bool principal = m_principal->matches(candidate);
    const Entry *match = nullptr;
    for (const Entry &entry : m_entries) {
        const bool same = ApiToken::sameDigest(entry.digest, given);
        match = same ? &entry : match;
    }
    if (principal)
        return ApiGrant{ApiPrincipalTokenId, {}};
    if (match)
        return ApiGrant{match->token.id, match->token.name};
    return std::nullopt;
}

void ApiTokenRegistry::prepareDerived(const QObject *owner, Preparation prepare)
{
    m_preparations.remove(owner);
    for (Entry &entry : m_entries)
        entry.prepared.remove(owner);
    if (!prepare)
        return;
    for (Entry &entry : m_entries) {
        const QString secret = m_storage.secret(entry.token.id);
        if (!secret.isEmpty())
            entry.prepared.insert(owner, prepare(secret));
    }
    m_preparations.insert(owner, std::move(prepare));
}

std::optional<ApiGrant> ApiTokenRegistry::authenticateDerived(const QObject *owner, const Derivation &finish,
                                                              const QByteArray &given) const
{
    const Preparation prepare = m_preparations.value(owner);
    if (!prepare)
        return std::nullopt;
    const QByteArray expected = ApiToken::digest(QString::fromLatin1(given));
    const auto matches = [&](const QByteArray &prepared) {
        return !prepared.isEmpty() && ApiToken::sameDigest(ApiToken::digest(QString::fromLatin1(finish(prepared))), expected);
    };
    const QString principalSecret = m_principal->value();
    const bool principal = !principalSecret.isEmpty() && matches(prepare(principalSecret));
    const Entry *match = nullptr;
    for (const Entry &entry : m_entries) {
        const bool same = matches(entry.prepared.value(owner));
        match = same ? &entry : match;
    }
    if (principal)
        return ApiGrant{ApiPrincipalTokenId, {}};
    if (match)
        return ApiGrant{match->token.id, match->token.name};
    return std::nullopt;
}

ApiPermissions ApiTokenRegistry::permissions(const QString &tokenId) const
{
    if (tokenId == ApiPrincipalTokenId)
        return allApiPermissions();
    const Entry *entry = find(tokenId);
    return entry ? entry->token.permissions : ApiPermissions();
}

void ApiTokenRegistry::markUsed(const QString &tokenId)
{
    Entry *entry = find(tokenId);
    if (!entry)
        return;
    const QDateTime time = now();
    const QDateTime previous = entry->token.lastUsedAt;
    if (previous.isValid() && previous.secsTo(time) < LastUsedSaveSeconds)
        return;
    entry->token.lastUsedAt = time;
    store(*entry);
}

QString ApiTokenRegistry::issue(const QString &name, ApiPermissions permissions)
{
    const QString clean = cleanName(name);
    if (clean.isEmpty())
        return {};
    const QString secret = ApiToken::generate();
    ApiClientToken token{QUuid::createUuid().toString(QUuid::WithoutBraces), clean, permissions, now(), {}};
    if (!m_storage.add(token, secret))
        return {};
    m_entries.append({token, ApiToken::digest(secret), prepared(secret)});
    m_model->append({token, ApiToken::mask(secret)});
    qCInfo(lcApi) << "Token extra da API criado:" << token.id << apiPermissionKeys(permissions);
    return secret;
}

QString ApiTokenRegistry::create(const QString &name)
{
    return issue(name, ApiPermission::Read);
}

bool ApiTokenRegistry::rename(const QString &tokenId, const QString &name)
{
    Entry *entry = find(tokenId);
    const QString clean = cleanName(name);
    if (!entry || clean.isEmpty())
        return false;
    if (entry->token.name == clean)
        return true;
    entry->token.name = clean;
    store(*entry);
    emit renamed(tokenId, clean);
    return true;
}

bool ApiTokenRegistry::setPermission(const QString &tokenId, const QString &key, bool granted)
{
    Entry *entry = find(tokenId);
    const std::optional<ApiPermission> permission = apiPermissionFromKey(key);
    if (!entry || !permission)
        return false;
    ApiPermissions next = entry->token.permissions;
    next.setFlag(*permission, granted);
    if (next == entry->token.permissions)
        return true;
    entry->token.permissions = next;
    store(*entry);
    qCInfo(lcApi) << "Permissões do token" << tokenId << apiPermissionKeys(next);
    return true;
}

bool ApiTokenRegistry::revoke(const QString &tokenId)
{
    if (!find(tokenId))
        return false;
    m_entries.removeIf([&tokenId](const Entry &entry) { return entry.token.id == tokenId; });
    m_storage.remove(tokenId);
    m_model->remove(tokenId);
    qCInfo(lcApi) << "Token extra da API revogado:" << tokenId;
    emit revoked(tokenId);
    return true;
}

// Um token novo, já preparado para cada servidor que pediu.
QHash<const QObject *, QByteArray> ApiTokenRegistry::prepared(const QString &secret) const
{
    QHash<const QObject *, QByteArray> result;
    for (auto it = m_preparations.cbegin(); it != m_preparations.cend(); ++it)
        result.insert(it.key(), it.value()(secret));
    return result;
}

ApiTokenRegistry::Entry *ApiTokenRegistry::find(const QString &tokenId)
{
    return const_cast<Entry *>(std::as_const(*this).find(tokenId));
}

const ApiTokenRegistry::Entry *ApiTokenRegistry::find(const QString &tokenId) const
{
    for (const Entry &entry : m_entries) {
        if (entry.token.id == tokenId)
            return &entry;
    }
    return nullptr;
}

void ApiTokenRegistry::store(const Entry &entry)
{
    m_storage.save(entry.token);
    m_model->update(entry.token);
}

QDateTime ApiTokenRegistry::now() const
{
    return m_clock ? m_clock() : QDateTime::currentDateTime();
}

// Uma linha só, sem espaços sobrando, até MaxNameLength.
QString ApiTokenRegistry::cleanName(const QString &name)
{
    return name.simplified().left(MaxNameLength).trimmed();
}

} // namespace fourclip

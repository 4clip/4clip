#include "RecoveryStore.h"

#include "MapValues.h"

#include <QJsonObject>

#include <optional>

namespace fourclip::placar {

namespace {

const QString SavedAtKey = QStringLiteral("savedAt");
const QString GameKey = QStringLiteral("game");
const QString UidKey = QStringLiteral("uid");

qint64 savedAtOf(const QVariant &entry)
{
    return MapValues::nonNegative(entry.toMap().value(SavedAtKey), 0);
}

} // namespace

RecoveryStore::RecoveryStore(const QString &filePath)
    : m_file(filePath)
{
    if (const std::optional<QJsonObject> saved = m_file.read())
        m_entries = saved->toVariantMap();
}

bool RecoveryStore::save(const QVariantMap &game, qint64 wallMs)
{
    const QString uid = game.value(UidKey).toString();
    if (uid.isEmpty())
        return false;
    m_entries.insert(uid, QVariantMap {{SavedAtKey, wallMs}, {GameKey, game}});
    while (m_entries.size() > MaxGames)
        dropOldest();
    return m_file.write(QJsonObject::fromVariantMap(m_entries));
}

QVariantMap RecoveryStore::find(const QString &uid) const
{
    if (uid.isEmpty())
        return {};
    return m_entries.value(uid).toMap().value(GameKey).toMap();
}

void RecoveryStore::dropOldest()
{
    auto oldest = m_entries.begin();
    for (auto entry = m_entries.begin(); entry != m_entries.end(); ++entry) {
        if (savedAtOf(entry.value()) < savedAtOf(oldest.value()))
            oldest = entry;
    }
    m_entries.erase(oldest);
}

} // namespace fourclip::placar

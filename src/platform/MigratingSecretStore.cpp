#include "MigratingSecretStore.h"

namespace fourclip {

MigratingSecretStore::MigratingSecretStore(std::unique_ptr<SecretStore> current, std::unique_ptr<SecretStore> legacy)
    : m_current(std::move(current))
    , m_legacy(std::move(legacy))
{
}

QString MigratingSecretStore::read(const QString &key) const
{
    return lookup(key).value;
}

SecretStore::Lookup MigratingSecretStore::lookup(const QString &key) const
{
    const Lookup current = m_current->lookup(key);
    if (current.status != Lookup::Status::Missing)
        return current;
    const Lookup legacy = m_legacy->lookup(key);
    if (legacy.status == Lookup::Status::Found)
        m_current->write(key, legacy.value);
    // Falha no cofre antigo não é falha do atual: para quem lê, o segredo só não existe.
    return legacy.status == Lookup::Status::Found ? legacy : current;
}

bool MigratingSecretStore::write(const QString &key, const QString &value)
{
    return m_current->write(key, value);
}

void MigratingSecretStore::remove(const QString &key)
{
    m_current->remove(key);
    m_legacy->remove(key);
}

} // namespace fourclip

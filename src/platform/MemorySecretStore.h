#pragma once

#include "SecretStore.h"

#include <QHash>

namespace airo {

// Cofre em memória: some ao fechar o app. Para testes e sistemas sem cofre implementado.
class MemorySecretStore final : public SecretStore
{
public:
    QString read(const QString &key) const override { return m_values.value(key); }
    bool write(const QString &key, const QString &value) override
    {
        m_values.insert(key, value);
        return true;
    }
    void remove(const QString &key) override { m_values.remove(key); }

private:
    QHash<QString, QString> m_values;
};

} // namespace airo

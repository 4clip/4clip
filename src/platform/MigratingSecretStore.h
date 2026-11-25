#pragma once

#include "SecretStore.h"

#include <memory>

namespace fourclip {

// Cofre que traz os segredos gravados com o nome antigo do app (Airo, nas 0.1.x): lê o atual e,
// quando falta, procura no antigo e copia para o atual. Gravar e apagar valem para o atual; apagar
// também tira do antigo, para o segredo não voltar na próxima leitura.
class MigratingSecretStore final : public SecretStore
{
public:
    MigratingSecretStore(std::unique_ptr<SecretStore> current, std::unique_ptr<SecretStore> legacy);

    QString read(const QString &key) const override;
    Lookup lookup(const QString &key) const override;
    bool write(const QString &key, const QString &value) override;
    void remove(const QString &key) override;

private:
    std::unique_ptr<SecretStore> m_current;
    std::unique_ptr<SecretStore> m_legacy;
};

} // namespace fourclip

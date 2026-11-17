#pragma once

#include <QString>

namespace take {

// Cofre de segredos (chaves de transmissão, tokens). Segredos nunca vão para o preset:
// ficam no cofre do sistema e só abrem neste computador.
// Implementações: KeychainSecretStore (macOS) e MemorySecretStore (testes e outros sistemas).
class SecretStore
{
public:
    virtual ~SecretStore() = default;

    // Vazio se não existe.
    virtual QString read(const QString &key) const = 0;
    virtual bool write(const QString &key, const QString &value) = 0;
    virtual void remove(const QString &key) = 0;
};

} // namespace take

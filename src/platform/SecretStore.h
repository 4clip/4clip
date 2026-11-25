#pragma once

#include <QString>

#include <utility>

namespace fourclip {

// Cofre de segredos (chaves de transmissão, tokens). Segredos nunca vão para o preset:
// ficam no cofre do sistema e só abrem neste computador.
// Implementações: KeychainSecretStore (macOS), WindowsSecretStore (Gerenciador de Credenciais),
// LibsecretSecretStore (Secret Service no Linux) e MemorySecretStore (testes e Linux sem libsecret).
class SecretStore
{
public:
    virtual ~SecretStore() = default;

    // Leitura que separa "não existe" de "não deu para ler" (cofre bloqueado, acesso negado).
    // Quem cria o segredo quando falta precisa disso para não sobrescrever um que existe.
    struct Lookup
    {
        enum class Status { Found, Missing, Failed };
        Status status = Status::Missing;
        QString value;
    };

    // Vazio se não existe (ou se não deu para ler).
    virtual QString read(const QString &key) const = 0;
    // Padrão: vazio conta como "não existe". Cofres que podem falhar sobrescrevem.
    virtual Lookup lookup(const QString &key) const
    {
        QString value = read(key);
        return {value.isEmpty() ? Lookup::Status::Missing : Lookup::Status::Found, std::move(value)};
    }
    virtual bool write(const QString &key, const QString &value) = 0;
    virtual void remove(const QString &key) = 0;
};

} // namespace fourclip

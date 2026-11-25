#pragma once

#include "SecretStore.h"

#include <string>

namespace fourclip {

// Chaves no Gerenciador de Credenciais do Windows, como credencial genérica "<serviço>/<chave>".
// Ficam só neste computador e só para o usuário do Windows que as gravou.
class WindowsSecretStore final : public SecretStore
{
public:
    explicit WindowsSecretStore(QString service);

    QString read(const QString &key) const override;
    Lookup lookup(const QString &key) const override;
    bool write(const QString &key, const QString &value) override;
    void remove(const QString &key) override;

private:
    std::wstring target(const QString &key) const;

    QString m_service;
};

} // namespace fourclip

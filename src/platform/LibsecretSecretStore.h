#pragma once

#include "SecretStore.h"

namespace fourclip {

// Chaves no Secret Service do Linux (GNOME Keyring, KWallet) pela libsecret, com os atributos
// "service" e "account". Sem serviço rodando (sessão sem D-Bus), a leitura dá Failed.
class LibsecretSecretStore final : public SecretStore
{
public:
    explicit LibsecretSecretStore(QString service);

    QString read(const QString &key) const override;
    Lookup lookup(const QString &key) const override;
    bool write(const QString &key, const QString &value) override;
    void remove(const QString &key) override;

private:
    QString m_service;
};

} // namespace fourclip

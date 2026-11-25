#pragma once

#include "SecretStore.h"

namespace fourclip {

// Chaves no Keychain do macOS, como "senha genérica" do serviço `service`.
class KeychainSecretStore final : public SecretStore
{
public:
    explicit KeychainSecretStore(QString service);

    QString read(const QString &key) const override;
    Lookup lookup(const QString &key) const override;
    bool write(const QString &key, const QString &value) override;
    void remove(const QString &key) override;

private:
    QString m_service;
};

} // namespace fourclip

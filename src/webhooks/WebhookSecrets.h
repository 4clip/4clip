#pragma once

#include <QHash>
#include <QString>

namespace fourclip {

class SecretStore;

// Segredos dos webhooks no cofre do sistema (nunca no QSettings nem no histórico):
//   webhooks/<id>/secret      segredo HMAC da assinatura
//   webhooks/<id>/header/<n>  valor do cabeçalho extra número n (a partir de 0)
// O segredo HMAC fica em memória depois da primeira leitura (WebhookStore::load lê todos ao
// abrir): o envio roda na thread da interface, e o Keychain pode demorar ou abrir um diálogo
// de permissão. Uma leitura que falhou também fica guardada (vazia) até gravar um novo.
class WebhookSecrets
{
public:
    static constexpr int RandomBytes = 32;

    explicit WebhookSecrets(SecretStore *store);

    // Vazio se não existe ou o cofre não deixou ler.
    QString secret(const QString &webhookId) const;
    bool setSecret(const QString &webhookId, const QString &secret);
    QString headerValue(const QString &webhookId, int index) const;
    bool setHeaderValue(const QString &webhookId, int index, const QString &value);
    // Apaga os valores de cabeçalho a partir de `firstIndex` (até `previousCount`).
    void removeHeaderValues(const QString &webhookId, int firstIndex, int previousCount);
    void removeAll(const QString &webhookId, int headerCount);

    // "whsec_" + 32 bytes aleatórios do sistema em base64url.
    static QString generate();

private:
    static QString secretKey(const QString &webhookId);
    static QString headerKey(const QString &webhookId, int index);

    SecretStore *m_store = nullptr;
    mutable QHash<QString, QString> m_secrets; // por webhookId, como estava no cofre
};

} // namespace fourclip

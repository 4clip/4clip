#pragma once

#include "Webhook.h"
#include "WebhookSecrets.h"

#include <QHash>
#include <QList>

class QSettings;

namespace fourclip {

class SecretStore;

// Guarda os webhooks deste computador: a lista (sem segredos) no QSettings do app, em
// "webhooks/list" como JSON, e o segredo HMAC e os valores dos cabeçalhos no cofre.
class WebhookStore
{
public:
    WebhookStore(QSettings *settings, SecretStore *secrets);

    // Os webhooks com os valores dos cabeçalhos lidos do cofre. Itens sem id ou com URL
    // inválida (arquivo mexido à mão) ficam de fora.
    QList<Webhook> load();
    void save(const QList<Webhook> &hooks);
    // Apaga o segredo e os cabeçalhos do webhook do cofre.
    void forget(const Webhook &hook);

    WebhookSecrets &secrets() { return m_secrets; }
    const WebhookSecrets &secrets() const { return m_secrets; }

    // "wh_" + 12 caracteres hexadecimais aleatórios.
    static QString newId();

private:
    void saveHeaderValues(const Webhook &hook);

    QSettings *m_settings = nullptr;
    WebhookSecrets m_secrets;
    // Valores dos cabeçalhos como estão no cofre: só o que mudou é gravado de novo.
    QHash<QString, QStringList> m_headerValues;
};

} // namespace fourclip

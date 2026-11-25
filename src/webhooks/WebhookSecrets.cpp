#include "WebhookSecrets.h"

#include "Logging.h"
#include "SecretStore.h"

#include <QRandomGenerator>

#include <array>

namespace fourclip {

WebhookSecrets::WebhookSecrets(SecretStore *store)
    : m_store(store)
{
    Q_ASSERT(store);
}

QString WebhookSecrets::secret(const QString &webhookId) const
{
    const auto cached = m_secrets.constFind(webhookId);
    if (cached != m_secrets.cend())
        return *cached;
    const QString value = m_store->read(secretKey(webhookId));
    m_secrets.insert(webhookId, value);
    return value;
}

bool WebhookSecrets::setSecret(const QString &webhookId, const QString &secret)
{
    const bool ok = m_store->write(secretKey(webhookId), secret);
    if (ok)
        m_secrets.insert(webhookId, secret);
    else
        qCWarning(lcWebhooks) << "Não foi possível guardar o segredo do webhook no cofre do sistema";
    return ok;
}

QString WebhookSecrets::headerValue(const QString &webhookId, int index) const
{
    return m_store->read(headerKey(webhookId, index));
}

bool WebhookSecrets::setHeaderValue(const QString &webhookId, int index, const QString &value)
{
    if (value.isEmpty()) {
        m_store->remove(headerKey(webhookId, index));
        return true;
    }
    const bool ok = m_store->write(headerKey(webhookId, index), value);
    if (!ok)
        qCWarning(lcWebhooks) << "Não foi possível guardar um cabeçalho do webhook no cofre do sistema";
    return ok;
}

void WebhookSecrets::removeHeaderValues(const QString &webhookId, int firstIndex, int previousCount)
{
    for (int index = firstIndex; index < previousCount; ++index)
        m_store->remove(headerKey(webhookId, index));
}

void WebhookSecrets::removeAll(const QString &webhookId, int headerCount)
{
    m_store->remove(secretKey(webhookId));
    m_secrets.remove(webhookId);
    removeHeaderValues(webhookId, 0, headerCount);
}

QString WebhookSecrets::generate()
{
    std::array<quint32, RandomBytes / sizeof(quint32)> words {};
    QRandomGenerator::system()->fillRange(words.data(), qsizetype(words.size()));
    const QByteArray bytes(reinterpret_cast<const char *>(words.data()), RandomBytes);
    return QStringLiteral("whsec_")
        + QString::fromLatin1(bytes.toBase64(QByteArray::Base64UrlEncoding | QByteArray::OmitTrailingEquals));
}

QString WebhookSecrets::secretKey(const QString &webhookId)
{
    return QStringLiteral("webhooks/%1/secret").arg(webhookId);
}

QString WebhookSecrets::headerKey(const QString &webhookId, int index)
{
    return QStringLiteral("webhooks/%1/header/%2").arg(webhookId).arg(index);
}

} // namespace fourclip

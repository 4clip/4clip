#include "WebhookStore.h"

#include "Logging.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QRandomGenerator>
#include <QSettings>

namespace fourclip {

namespace {

const QString ListKey = QStringLiteral("webhooks/list");
const QString HeadersKey = QStringLiteral("headers");
const QString ValueKey = QStringLiteral("value");
constexpr int IdBytes = 6;

// O mapa que vai para o QSettings: os valores dos cabeçalhos ficam no cofre.
QVariantMap withoutHeaderValues(const Webhook &hook)
{
    QVariantMap map = hook.toMap();
    QVariantList headers = map.value(HeadersKey).toList();
    for (QVariant &header : headers) {
        QVariantMap item = header.toMap();
        item.remove(ValueKey);
        header = item;
    }
    map.insert(HeadersKey, headers);
    return map;
}

} // namespace

WebhookStore::WebhookStore(QSettings *settings, SecretStore *secrets)
    : m_settings(settings)
    , m_secrets(secrets)
{
    Q_ASSERT(settings);
}

QList<Webhook> WebhookStore::load()
{
    QList<Webhook> hooks;
    const QJsonArray list = QJsonDocument::fromJson(m_settings->value(ListKey).toByteArray()).array();
    for (const QJsonValue &value : list) {
        Webhook hook = Webhook::fromMap(value.toObject().toVariantMap());
        if (hook.id.isEmpty() || !Webhook::isValidUrl(hook.url)) {
            qCWarning(lcWebhooks) << "Webhook ignorado nas configurações:" << hook.id;
            continue;
        }
        QStringList values;
        for (int index = 0; index < hook.headers.size(); ++index) {
            hook.headers[index].value = m_secrets.headerValue(hook.id, index);
            values.append(hook.headers[index].value);
        }
        m_headerValues.insert(hook.id, values);
        m_secrets.secret(hook.id); // lê agora, não no primeiro envio (ver WebhookSecrets)
        hooks.append(hook);
    }
    return hooks;
}

void WebhookStore::save(const QList<Webhook> &hooks)
{
    QJsonArray list;
    for (const Webhook &hook : hooks) {
        list.append(QJsonObject::fromVariantMap(withoutHeaderValues(hook)));
        saveHeaderValues(hook);
    }
    m_settings->setValue(ListKey, QJsonDocument(list).toJson(QJsonDocument::Compact));
    m_settings->sync();
}

void WebhookStore::forget(const Webhook &hook)
{
    const int stored = int(m_headerValues.take(hook.id).size());
    m_secrets.removeAll(hook.id, qMax(stored, int(hook.headers.size())));
}

QString WebhookStore::newId()
{
    QByteArray bytes(IdBytes, Qt::Uninitialized);
    for (char &byte : bytes)
        byte = char(QRandomGenerator::system()->bounded(256));
    return QStringLiteral("wh_") + QString::fromLatin1(bytes.toHex());
}

void WebhookStore::saveHeaderValues(const Webhook &hook)
{
    const QStringList stored = m_headerValues.value(hook.id);
    QStringList values;
    for (int index = 0; index < hook.headers.size(); ++index) {
        const QString &value = hook.headers.at(index).value;
        if (index >= stored.size() || stored.at(index) != value)
            m_secrets.setHeaderValue(hook.id, index, value);
        values.append(value);
    }
    m_secrets.removeHeaderValues(hook.id, int(values.size()), int(stored.size()));
    m_headerValues.insert(hook.id, values);
}

} // namespace fourclip

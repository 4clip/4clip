#pragma once

#include <QJsonObject>
#include <QList>
#include <QString>
#include <QVariantList>

namespace fourclip {

// Um evento que o 4clip avisa por webhook (catálogo da tela Novo webhook).
struct WebhookEventInfo
{
    QString name; // nome técnico: "stream.started"
    QString group; // chave do grupo: "stream"
    const char *label = nullptr; // QT_TRANSLATE_NOOP("WebhookEvents", ...)
    const char *when = nullptr;
    QByteArray example; // `data` de exemplo, em JSON
    // Eventos que dependem de algo que o 4clip não tem agora (ex.: um plugin ativo que publique).
    const char *unavailableReason = nullptr;

    bool available() const { return unavailableReason == nullptr; }
};

// Eventos de webhook do próprio 4clip. Evento novo = uma linha na tabela de WebhookEvents.cpp
// e quem o emite (WebhookEventSource). O formato de cada `data` está em docs/WEBHOOKS.md.
// Eventos de plugins (hymn.changed…) não ficam aqui: o catálogo da tela é o WebhookCatalog.
namespace WebhookEvents {

// Fora do catálogo: "Enviar teste" e a ação de gatilho "Enviar webhook".
inline const QString TestEvent = QStringLiteral("test");
inline const QString TriggerEvent = QStringLiteral("trigger.fired");

const QList<WebhookEventInfo> &all();
const WebhookEventInfo *find(const QString &name);
// Do 4clip (os que o operador assina). "test" e "trigger.fired" não contam.
bool isKnown(const QString &name);
// Pode ser assinado: do 4clip ou com cara de evento de plugin ("hymn.changed"). Um webhook
// guarda o evento de um plugin desativado; quem confere se ele existe agora é o WebhookCatalog.
bool isValidName(const QString &name);
// Do 4clip, "test" ou "trigger.fired": um plugin não declara (PluginContext::Services::isReservedEvent).
bool isReserved(const QString &name);
// Esperados de plugins (hymn.changed, bible.changed): desligados até um plugin ativo declarar.
const QList<WebhookEventInfo> &awaited();
// Chaves dos grupos na ordem da tela ("stream", …, "church", …) e o nome traduzido de cada um.
QStringList groupKeys();
QString groupName(const QString &key);
// {name, label, when, available, reason} traduzido, para a tela.
QVariantMap describe(const WebhookEventInfo &info);
// `data` de exemplo (do 4clip, dos esperados, de "test" e "trigger.fired"); vazio se não existe.
QJsonObject example(const QString &name);

} // namespace WebhookEvents
} // namespace fourclip

#pragma once

#include <QJsonObject>
#include <QList>
#include <QString>
#include <QVariantList>

namespace take {

// Um evento que o Take avisa por webhook (catálogo da tela Novo webhook).
struct WebhookEventInfo
{
    QString name; // nome técnico: "stream.started"
    QString group; // chave do grupo: "stream"
    const char *label = nullptr; // QT_TRANSLATE_NOOP("WebhookEvents", ...)
    const char *when = nullptr;
    QByteArray example; // `data` de exemplo, em JSON
    // Eventos que ainda dependem de algo que o Take não tem (ex.: o plugin publicar o hino).
    const char *unavailableReason = nullptr;

    bool available() const { return unavailableReason == nullptr; }
};

// Catálogo dos eventos de webhook. Evento novo = uma linha na tabela de WebhookEvents.cpp
// e quem o emite (WebhookEventSource). O formato de cada `data` está em docs/WEBHOOKS.md.
namespace WebhookEvents {

// Fora do catálogo: "Enviar teste" e a ação de gatilho "Enviar webhook".
inline const QString TestEvent = QStringLiteral("test");
inline const QString TriggerEvent = QStringLiteral("trigger.fired");

const QList<WebhookEventInfo> &all();
const WebhookEventInfo *find(const QString &name);
// Do catálogo (os que o operador assina). "test" e "trigger.fired" não contam.
bool isKnown(const QString &name);
// Grupos traduzidos, na ordem da tela:
// [{key, name, events: [{name, label, when, available, reason}]}]
QVariantList catalog();
// `data` de exemplo (inclusive de "test" e "trigger.fired"); vazio se o nome não existe.
QJsonObject example(const QString &name);

} // namespace WebhookEvents
} // namespace take

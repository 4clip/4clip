#include "WebhookCatalog.h"

#include "WebhookEvents.h"

#include <QCoreApplication>

#include <algorithm>

namespace fourclip {

namespace {

const QString ChurchGroup = QStringLiteral("church");

QString translated(const char *text)
{
    return QCoreApplication::translate("WebhookCatalog", text);
}

QVariantMap describe(const ExternalWebhookEvent &event)
{
    return {{QStringLiteral("name"), event.name}, {QStringLiteral("label"), event.label},
        {QStringLiteral("when"), event.when}, {QStringLiteral("available"), true},
        {QStringLiteral("reason"), QString()}};
}

QVariantMap describeOrphan(const QString &name)
{
    return {{QStringLiteral("name"), name},
        {QStringLiteral("label"), translated(QT_TRANSLATE_NOOP("WebhookCatalog", "Evento de plugin"))},
        {QStringLiteral("when"),
            translated(QT_TRANSLATE_NOOP("WebhookCatalog", "Evento de um plugin que não está ativo agora."))},
        {QStringLiteral("available"), false},
        {QStringLiteral("reason"), translated(QT_TRANSLATE_NOOP("WebhookCatalog", "Plugin desativado"))}};
}

bool isAwaited(const QString &name)
{
    const QList<WebhookEventInfo> &list = WebhookEvents::awaited();
    return std::any_of(list.cbegin(), list.cend(), [&](const WebhookEventInfo &info) { return info.name == name; });
}

} // namespace

bool WebhookCatalog::setExternal(const QList<ExternalWebhookEvent> &events)
{
    const QStringList groups = WebhookEvents::groupKeys();
    QList<ExternalWebhookEvent> accepted;
    QStringList names;
    for (ExternalWebhookEvent event : events) {
        if (!WebhookEvents::isValidName(event.name) || WebhookEvents::isReserved(event.name) || names.contains(event.name))
            continue;
        if (!groups.contains(event.group))
            event.group = ChurchGroup;
        names.append(event.name);
        accepted.append(event);
    }
    if (accepted == m_external)
        return false;
    m_external = accepted;
    return true;
}

bool WebhookCatalog::isExternal(const QString &name) const
{
    return external(name) != nullptr;
}

bool WebhookCatalog::isAvailable(const QString &name) const
{
    return WebhookEvents::isKnown(name) || isExternal(name);
}

QStringList WebhookCatalog::availableNames() const
{
    QStringList names;
    for (const WebhookEventInfo &info : WebhookEvents::all())
        names.append(info.name);
    for (const ExternalWebhookEvent &event : m_external)
        names.append(event.name);
    return names;
}

QJsonObject WebhookCatalog::example(const QString &name) const
{
    const ExternalWebhookEvent *found = external(name);
    return found ? found->example : WebhookEvents::example(name);
}

Webhook::Problem WebhookCatalog::problem(const Webhook &draft, const std::optional<Webhook> &saved) const
{
    const Webhook::Problem basic = draft.problem();
    if (basic != Webhook::Problem::None)
        return basic;
    for (const QString &event : draft.events) {
        if (!isAvailable(event) && !(saved && saved->subscribes(event)))
            return Webhook::Problem::UnavailableEvent;
    }
    return Webhook::Problem::None;
}

QVariantList WebhookCatalog::groups(const QStringList &subscribed) const
{
    QVariantList list;
    for (const QString &key : WebhookEvents::groupKeys()) {
        list.append(QVariantMap {{QStringLiteral("key"), key}, {QStringLiteral("name"), WebhookEvents::groupName(key)},
            {QStringLiteral("events"), eventsOf(key, subscribed)}});
    }
    return list;
}

// Do 4clip, dos plugins ativos, os esperados que nenhum plugin declara e (em Igreja) os órfãos.
QVariantList WebhookCatalog::eventsOf(const QString &groupKey, const QStringList &subscribed) const
{
    QVariantList events;
    for (const WebhookEventInfo &info : WebhookEvents::all()) {
        if (info.group == groupKey)
            events.append(WebhookEvents::describe(info));
    }
    for (const ExternalWebhookEvent &event : m_external) {
        if (event.group == groupKey)
            events.append(describe(event));
    }
    for (const WebhookEventInfo &info : WebhookEvents::awaited()) {
        if (info.group == groupKey && !isExternal(info.name))
            events.append(WebhookEvents::describe(info));
    }
    if (groupKey == ChurchGroup)
        events.append(orphans(subscribed));
    return events;
}

QVariantList WebhookCatalog::orphans(const QStringList &subscribed) const
{
    QVariantList events;
    QStringList seen;
    for (const QString &name : subscribed) {
        if (isAvailable(name) || isAwaited(name) || seen.contains(name))
            continue;
        seen.append(name);
        events.append(describeOrphan(name));
    }
    return events;
}

const ExternalWebhookEvent *WebhookCatalog::external(const QString &name) const
{
    const auto found = std::find_if(m_external.cbegin(), m_external.cend(),
        [&](const ExternalWebhookEvent &event) { return event.name == name; });
    return found != m_external.cend() ? &*found : nullptr;
}

} // namespace fourclip

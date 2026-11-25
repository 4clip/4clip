#include "WebhookModel.h"

#include "WebhookTimes.h"

#include <algorithm>
#include <utility>

namespace fourclip {

WebhookModel::WebhookModel(std::function<QDateTime()> now, QObject *parent)
    : QAbstractListModel(parent)
    , m_now(std::move(now))
{
    Q_ASSERT(m_now);
}

int WebhookModel::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : count();
}

QVariant WebhookModel::data(const QModelIndex &index, int role) const
{
    if (!checkIndex(index, CheckIndexOption::IndexIsValid | CheckIndexOption::ParentIsInvalid))
        return {};
    const Row &row = m_rows.at(index.row());
    switch (role) {
    case WebhookIdRole: return row.hook.id;
    case NameRole: return row.hook.name;
    case MethodRole: return row.hook.methodName();
    case UrlRole: return row.hook.url;
    case EventsRole: return row.hook.events;
    case LastCodeRole: return row.hasLast ? row.lastCode : -1;
    case LastDurationMsRole: return row.hasLast ? row.lastDurationMs : qint64(-1);
    case LastWhenRole: return WebhookTimes::shortWhen(row.lastAt, m_now());
    case StatusRole: return status(row);
    case ActiveRole: return row.hook.active;
    case FailingRole: return row.hook.active && row.lastFailed;
    case AutoPausedRole: return row.hook.autoPaused;
    default: return {};
    }
}

QHash<int, QByteArray> WebhookModel::roleNames() const
{
    return {
        {WebhookIdRole, "webhookId"},
        {NameRole, "name"},
        {MethodRole, "method"},
        {UrlRole, "url"},
        {EventsRole, "events"},
        {LastCodeRole, "lastCode"},
        {LastDurationMsRole, "lastDurationMs"},
        {LastWhenRole, "lastWhen"},
        {StatusRole, "status"},
        {ActiveRole, "active"},
        {FailingRole, "failing"},
        {AutoPausedRole, "autoPaused"},
    };
}

QList<Webhook> WebhookModel::webhooks() const
{
    QList<Webhook> hooks;
    for (const Row &row : m_rows)
        hooks.append(row.hook);
    return hooks;
}

std::optional<Webhook> WebhookModel::find(const QString &id) const
{
    const int row = rowOf(id);
    return row < 0 ? std::nullopt : std::optional<Webhook>(m_rows.at(row).hook);
}

int WebhookModel::rowOf(const QString &id) const
{
    for (int row = 0; row < m_rows.size(); ++row) {
        if (m_rows.at(row).hook.id == id)
            return row;
    }
    return -1;
}

void WebhookModel::setWebhooks(const QList<Webhook> &hooks)
{
    beginResetModel();
    m_rows.clear();
    for (const Webhook &hook : hooks)
        m_rows.append(rowFor(hook));
    endResetModel();
    emit countChanged();
}

void WebhookModel::append(const Webhook &hook)
{
    beginInsertRows({}, count(), count());
    m_rows.append(rowFor(hook));
    endInsertRows();
    emit countChanged();
}

bool WebhookModel::replace(const Webhook &hook)
{
    const int row = rowOf(hook.id);
    if (row < 0)
        return false;
    const Row before = m_rows.at(row);
    m_rows[row].hook = hook;
    notify(row, changedRoles(before, m_rows.at(row)));
    return true;
}

void WebhookModel::remove(const QString &id)
{
    const int row = rowOf(id);
    if (row < 0)
        return;
    beginRemoveRows({}, row, row);
    m_rows.removeAt(row);
    endRemoveRows();
    emit countChanged();
}

void WebhookModel::setLastDelivery(const WebhookDelivery &delivery)
{
    const int row = rowOf(delivery.webhookId);
    if (row < 0)
        return;
    const Row before = m_rows.at(row);
    Row &after = m_rows[row];
    after.hasLast = true;
    after.lastCode = delivery.statusCode;
    after.lastDurationMs = delivery.durationMs;
    after.lastAt = delivery.createdAt;
    after.lastFailed = !delivery.succeeded();
    notify(row, changedRoles(before, after));
}

void WebhookModel::refreshTimes()
{
    if (!m_rows.isEmpty())
        emit dataChanged(index(0), index(count() - 1), {LastWhenRole});
}

QString WebhookModel::status(const Row &row)
{
    if (!row.hook.active)
        return QStringLiteral("paused");
    return row.lastFailed ? QStringLiteral("failing") : QStringLiteral("active");
}

QList<int> WebhookModel::changedRoles(const Row &before, const Row &after)
{
    QList<int> roles;
    const auto check = [&](bool changed, std::initializer_list<int> affected) {
        if (changed)
            roles.append(affected);
    };
    check(before.hook.name != after.hook.name, {NameRole});
    check(before.hook.method != after.hook.method, {MethodRole});
    check(before.hook.url != after.hook.url, {UrlRole});
    check(before.hook.events != after.hook.events, {EventsRole});
    check(before.hook.active != after.hook.active, {ActiveRole, StatusRole, FailingRole});
    check(before.hook.autoPaused != after.hook.autoPaused, {AutoPausedRole});
    check(before.hasLast != after.hasLast || before.lastCode != after.lastCode, {LastCodeRole});
    check(before.hasLast != after.hasLast || before.lastDurationMs != after.lastDurationMs, {LastDurationMsRole});
    check(before.lastAt != after.lastAt, {LastWhenRole});
    check(before.lastFailed != after.lastFailed, {StatusRole, FailingRole});
    return roles;
}

void WebhookModel::notify(int row, QList<int> roles)
{
    std::sort(roles.begin(), roles.end());
    roles.erase(std::unique(roles.begin(), roles.end()), roles.end());
    if (!roles.isEmpty())
        emit dataChanged(index(row), index(row), roles);
}

WebhookModel::Row WebhookModel::rowFor(const Webhook &hook)
{
    Row row;
    row.hook = hook;
    return row;
}

} // namespace fourclip

#include "WebhookController.h"

#include "InputModel.h"
#include "Logging.h"
#include "TrainingMode.h"
#include "WebhookDeliveryLog.h"
#include "WebhookDeliveryModel.h"
#include "WebhookDispatcher.h"
#include "WebhookEnvelope.h"
#include "WebhookEvents.h"
#include "WebhookModel.h"
#include "WebhookPayloads.h"
#include "WebhookScheduler.h"
#include "WebhookSender.h"
#include "WebhookTester.h"
#include "WebhookTexts.h"

#include <utility>

namespace fourclip {

namespace {

const QString SecretKey = QStringLiteral("secret");
const QString HeadersKey = QStringLiteral("headers");
const QString SecretPrefix = QStringLiteral("whsec_");

QVariantList toVariantList(const QList<int> &values)
{
    QVariantList list;
    for (int value : values)
        list.append(value);
    return list;
}

} // namespace

WebhookController::WebhookController(Parts parts, QObject *parent)
    : QObject(parent)
    , m_store(parts.settings, parts.secrets)
    , m_inputs(parts.inputs)
    , m_scheduler(parts.scheduler)
    , m_projectName(std::move(parts.projectName))
    , m_fourclipVersion(std::move(parts.fourclipVersion))
{
    Q_ASSERT(m_inputs && m_scheduler && m_projectName);
    const auto now = [scheduler = m_scheduler] { return scheduler->now(); };
    m_hooks = new WebhookModel(now, this);
    m_log = new WebhookDeliveryLog(parts.historyFile, now, this);
    m_sender = new WebhookSender(this);
    m_dispatcher
        = new WebhookDispatcher({m_sender, m_scheduler, [this](const QString &id) { return m_hooks->find(id); },
                                    [this](const QString &id) { return secret(id); }, m_fourclipVersion},
            this);
    // Um envio em andamento termina depois de o webhook ser apagado: o resultado é descartado.
    connect(m_dispatcher, &WebhookDispatcher::updated, this, [this](const WebhookDelivery &delivery) {
        if (contains(delivery.webhookId))
            m_log->record(delivery);
    });
    connect(m_dispatcher, &WebhookDispatcher::finished, this, &WebhookController::onFinished);
    m_tester = new WebhookTester(m_sender, m_fourclipVersion, this);
    connect(m_tester, &WebhookTester::started, this, [this](const WebhookDelivery &delivery) {
        if (contains(delivery.webhookId))
            m_log->record(delivery);
    });
    connect(m_tester, &WebhookTester::finished, this, &WebhookController::onTestFinished);
    m_hooks->setWebhooks(m_store.load());
    loadLastDeliveries();
    selectFallback();
}

WebhookController::~WebhookController() = default;

WebhookDeliveryModel *WebhookController::deliveries() const
{
    return m_log->model();
}

void WebhookController::setSelectedId(const QString &id)
{
    if (id == m_selectedId || (!id.isEmpty() && !contains(id)))
        return;
    m_selectedId = id;
    m_log->show(id);
    emit selectedIdChanged();
    emit selectedChanged();
}

QVariantMap WebhookController::selected() const
{
    const std::optional<Webhook> hook = m_hooks->find(m_selectedId);
    if (!hook)
        return {};
    QVariantMap map = hook->toMap();
    QVariantList names;
    for (const WebhookHeader &header : hook->headers)
        names.append(QVariantMap {{QStringLiteral("name"), header.name}});
    map.insert(HeadersKey, names);
    return map;
}

QVariantList WebhookController::catalog() const
{
    return m_catalog.groups(subscribedEvents());
}

int WebhookController::maxDeliveries()
{
    return DeliveryHistory::MaxPerWebhook;
}

int WebhookController::retentionDays()
{
    return DeliveryHistory::RetentionDays;
}

QVariantMap WebhookController::choices()
{
    return {
        {QStringLiteral("retries"), toVariantList(Webhook::retryChoices())},
        {QStringLiteral("defaultRetries"), Webhook::DefaultRetries},
        {QStringLiteral("timeouts"), toVariantList(Webhook::timeoutChoices())},
        {QStringLiteral("defaultTimeout"), Webhook::DefaultTimeoutSeconds},
        {QStringLiteral("growingDelays"), toVariantList(Webhook::growingDelaysSeconds())},
        {QStringLiteral("fixedDelay"), Webhook::FixedDelaySeconds},
        {QStringLiteral("maxHeaders"), Webhook::MaxHeaders},
    };
}

QVariantMap WebhookController::names() const
{
    QVariantMap map;
    for (const Webhook &hook : m_hooks->webhooks())
        map.insert(hook.id, hook.name);
    return map;
}

QVariantMap WebhookController::blank() const
{
    QVariantMap map = Webhook().toMap();
    map.insert(SecretKey, generateSecret());
    return map;
}

QVariantMap WebhookController::webhook(const QString &id) const
{
    const std::optional<Webhook> hook = m_hooks->find(id);
    return hook ? hook->toMap() : QVariantMap();
}

QString WebhookController::problem(const QVariantMap &draft) const
{
    const Webhook hook = Webhook::fromMap(draft);
    return WebhookTexts::problem(m_catalog.problem(hook, m_hooks->find(hook.id)));
}

QString WebhookController::add(const QVariantMap &draft)
{
    Webhook hook = Webhook::fromMap(draft);
    if (m_catalog.problem(hook, std::nullopt) != Webhook::Problem::None)
        return {};
    hook.id = WebhookStore::newId();
    hook.active = true;
    hook.autoPaused = false;
    const QString given = draft.value(SecretKey).toString();
    m_store.secrets().setSecret(hook.id, given.startsWith(SecretPrefix) ? given : generateSecret());
    m_hooks->append(hook);
    m_store.save(m_hooks->webhooks());
    emit namesChanged(); // catálogo igual: um webhook novo só assina eventos disponíveis
    qCInfo(lcWebhooks) << "Webhook criado:" << hook.id;
    setSelectedId(hook.id);
    return hook.id;
}

bool WebhookController::update(const QString &id, const QVariantMap &draft)
{
    const std::optional<Webhook> existing = m_hooks->find(id);
    Webhook hook = Webhook::fromMap(draft);
    if (!existing || m_catalog.problem(hook, existing) != Webhook::Problem::None)
        return false;
    hook.id = id;
    const QVariantList orphansBefore = orphanEvents();
    hook.active = existing->active;
    hook.autoPaused = existing->autoPaused;
    const QString given = draft.value(SecretKey).toString();
    if (given.startsWith(SecretPrefix) && given != secret(id))
        m_store.secrets().setSecret(id, given);
    store(hook);
    if (hook.name != existing->name)
        emit namesChanged();
    if (orphanEvents() != orphansBefore)
        emit catalogChanged();
    return true;
}

void WebhookController::remove(const QString &id)
{
    const std::optional<Webhook> hook = m_hooks->find(id);
    if (!hook)
        return;
    const QVariantList orphansBefore = orphanEvents();
    m_dispatcher->cancel(id);
    m_store.forget(*hook);
    m_hooks->remove(id);
    m_store.save(m_hooks->webhooks());
    m_log->removeWebhook(id);
    m_failures.remove(id);
    emit namesChanged();
    if (orphanEvents() != orphansBefore)
        emit catalogChanged(); // um evento de plugin desativado saiu de Igreja
    qCInfo(lcWebhooks) << "Webhook apagado:" << id;
    if (m_selectedId == id) {
        m_selectedId.clear();
        selectFallback();
        if (m_selectedId.isEmpty()) {
            emit selectedIdChanged();
            emit selectedChanged();
        }
    }
}

void WebhookController::setActive(const QString &id, bool on)
{
    std::optional<Webhook> hook = m_hooks->find(id);
    if (!hook || hook->active == on)
        return;
    hook->active = on;
    hook->autoPaused = false;
    m_failures.remove(id);
    if (!on)
        m_dispatcher->cancel(id);
    store(*hook);
}

bool WebhookController::sendTest(const QString &id)
{
    const std::optional<Webhook> hook = m_hooks->find(id);
    if (!hook)
        return false;
    WebhookDelivery delivery = newDelivery(id, WebhookEvents::TestEvent, {});
    delivery.kind = WebhookDelivery::Kind::Test;
    m_tester->send(*hook, secret(id), delivery);
    return true;
}

bool WebhookController::sendDraftTest(const QVariantMap &draft)
{
    Webhook hook = Webhook::fromMap(draft);
    const Webhook::Problem problem = hook.problem();
    if (problem != Webhook::Problem::None && problem != Webhook::Problem::NoEvents)
        return false;
    QString key = draft.value(SecretKey).toString();
    if (key.isEmpty() && contains(hook.id))
        key = secret(hook.id);
    hook.id.clear(); // fora do histórico
    WebhookDelivery delivery = newDelivery({}, WebhookEvents::TestEvent, {});
    delivery.kind = WebhookDelivery::Kind::Test;
    m_tester->send(hook, key, delivery);
    return true;
}

bool WebhookController::resend(const QString &deliveryKey)
{
    const WebhookDelivery *original = m_log->history().find(deliveryKey);
    if (!original || !original->canResend())
        return false;
    const std::optional<Webhook> hook = m_hooks->find(original->webhookId);
    if (!hook || !hook->active)
        return false;
    WebhookDelivery copy;
    copy.key = WebhookDelivery::newKey();
    copy.webhookId = original->webhookId;
    copy.deliveryId = original->deliveryId;
    copy.event = original->event;
    copy.kind = WebhookDelivery::Kind::Redelivery;
    copy.createdAt = m_scheduler->now();
    copy.body = original->body;
    m_dispatcher->enqueue(copy);
    return true;
}

QString WebhookController::secret(const QString &id) const
{
    return m_store.secrets().secret(id);
}

QString WebhookController::regenerateSecret(const QString &id)
{
    if (!contains(id))
        return {};
    const QString value = generateSecret();
    m_store.secrets().setSecret(id, value);
    qCInfo(lcWebhooks) << "Segredo do webhook trocado:" << id;
    return value;
}

QString WebhookController::generateSecret() const
{
    return WebhookSecrets::generate();
}

QString WebhookController::examplePayload(const QString &event) const
{
    WebhookEnvelope envelope {QStringLiteral("dlv_9f31a2c4e7b0"), event, m_scheduler->now(), m_projectName(),
        m_fourclipVersion, m_catalog.example(event)};
    return QString::fromUtf8(envelope.body());
}

bool WebhookController::contains(const QString &id) const
{
    return !id.isEmpty() && m_hooks->rowOf(id) >= 0;
}

QString WebhookController::nameOf(const QString &id) const
{
    const std::optional<Webhook> hook = m_hooks->find(id);
    return hook ? hook->name : QString();
}

void WebhookController::publish(const QString &event, const QJsonObject &data)
{
    for (const Webhook &hook : m_hooks->webhooks()) {
        if (hook.active && hook.subscribes(event))
            enqueue(hook.id, event, data);
    }
}

void WebhookController::setExternalEvents(const QList<ExternalWebhookEvent> &events)
{
    if (m_catalog.setExternal(events))
        emit catalogChanged();
}

void WebhookController::publishExternal(const QString &event, const QJsonObject &data)
{
    if (m_catalog.isExternal(event))
        publish(event, data);
}

void WebhookController::retranslate()
{
    emit catalogChanged();
    m_hooks->refreshTimes();
    m_log->model()->refreshTimes();
}

bool WebhookController::sendTrigger(const QString &webhookId, InputId input, Trigger::When when)
{
    const std::optional<Webhook> hook = m_hooks->find(webhookId);
    // Modo treino: o gatilho não sai (enqueue o descartaria), então não conta como enviado.
    if (!hook || !hook->active || inTraining(m_training))
        return false;
    const QString whenName = when == Trigger::When::OffAir ? QStringLiteral("offAir") : QStringLiteral("onAir");
    enqueue(webhookId, WebhookEvents::TriggerEvent,
        {{QStringLiteral("input"), WebhookPayloads::input(*m_inputs, input)}, {QStringLiteral("when"), whenName}});
    return true;
}

WebhookDelivery WebhookController::newDelivery(
    const QString &webhookId, const QString &event, const QJsonObject &data) const
{
    WebhookDelivery delivery;
    delivery.key = WebhookDelivery::newKey();
    delivery.webhookId = webhookId;
    delivery.deliveryId = WebhookEnvelope::newDeliveryId();
    delivery.event = event;
    delivery.createdAt = m_scheduler->now();
    const QJsonObject payload = event == WebhookEvents::TestEvent ? WebhookEvents::example(event) : data;
    delivery.body
        = WebhookEnvelope {delivery.deliveryId, event, delivery.createdAt, m_projectName(), m_fourclipVersion, payload}
              .body();
    return delivery;
}

void WebhookController::enqueue(const QString &webhookId, const QString &event, const QJsonObject &data)
{
    if (inTraining(m_training))
        return;
    m_dispatcher->enqueue(newDelivery(webhookId, event, data));
}

void WebhookController::onTestFinished(const WebhookDelivery &delivery, const QString &message)
{
    if (contains(delivery.webhookId)) {
        m_log->record(delivery);
        m_hooks->setLastDelivery(delivery);
    }
    emit testFinished(delivery.webhookId, delivery.succeeded(), message);
}

void WebhookController::onFinished(const WebhookDelivery &delivery)
{
    if (!contains(delivery.webhookId))
        return;
    m_hooks->setLastDelivery(delivery);
    countFailure(delivery);
}

// Entregas que falharam todas as tentativas, seguidas. Testes não contam.
void WebhookController::countFailure(const WebhookDelivery &delivery)
{
    if (delivery.kind == WebhookDelivery::Kind::Test)
        return;
    if (delivery.succeeded()) {
        m_failures.remove(delivery.webhookId);
        return;
    }
    const int failures = ++m_failures[delivery.webhookId];
    const std::optional<Webhook> hook = m_hooks->find(delivery.webhookId);
    if (hook && hook->active && hook->autoPause && failures >= AutoPauseFailures)
        pauseAutomatically(*hook);
}

void WebhookController::pauseAutomatically(Webhook hook)
{
    qCWarning(lcWebhooks) << "Webhook pausado depois de" << AutoPauseFailures << "falhas seguidas:" << hook.id;
    hook.active = false;
    hook.autoPaused = true;
    m_failures.remove(hook.id);
    m_dispatcher->cancel(hook.id);
    store(hook);
}

void WebhookController::store(const Webhook &hook)
{
    m_hooks->replace(hook);
    m_store.save(m_hooks->webhooks());
    if (hook.id == m_selectedId)
        emit selectedChanged();
}

void WebhookController::selectFallback()
{
    if (m_selectedId.isEmpty() && m_hooks->count() > 0)
        setSelectedId(m_hooks->webhooks().constFirst().id);
}

QStringList WebhookController::subscribedEvents() const
{
    QStringList events;
    for (const Webhook &hook : m_hooks->webhooks())
        events.append(hook.events);
    return events;
}

QVariantList WebhookController::orphanEvents() const
{
    return m_catalog.orphans(subscribedEvents());
}

void WebhookController::loadLastDeliveries()
{
    for (const Webhook &hook : m_hooks->webhooks()) {
        if (const auto last = m_log->lastFinished(hook.id))
            m_hooks->setLastDelivery(*last);
    }
}

void WebhookController::setTrainingMode(TrainingMode *training)
{
    m_training = training;
}

} // namespace fourclip

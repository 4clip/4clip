#include "DeliveryHistory.h"
#include "DemoProject.h"
#include "InputModel.h"
#include "MemorySecretStore.h"
#include "WebhookController.h"
#include "WebhookDeliveryModel.h"
#include "WebhookDispatcher.h"
#include "WebhookEnvelope.h"
#include "WebhookModel.h"
#include "WebhookSender.h"
#include "WebhookTestSupport.h"

#include <QFile>
#include <QJsonDocument>
#include <QLoggingCategory>
#include <QScopeGuard>
#include <QSettings>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>

#include <memory>

using namespace fourclip;
using fourclip::test::FakeWebhookScheduler;
using fourclip::test::LocalHttpServer;

namespace {

constexpr int NetworkWaitMs = 5000;
constexpr int SettleMs = 300;
const QString Secret = QStringLiteral("whsec_teste");
const QList<QPair<QByteArray, QByteArray>> JsonHeader {{"Content-Type", "application/json"}};

// Conta as leituras do segredo HMAC: o envio não pode ir ao cofre (Keychain) a cada entrega.
class CountingSecretStore final : public SecretStore
{
public:
    mutable int secretReads = 0;

    QString read(const QString &key) const override
    {
        if (key.endsWith(QLatin1String("/secret")))
            ++secretReads;
        return m_inner.read(key);
    }
    bool write(const QString &key, const QString &value) override { return m_inner.write(key, value); }
    void remove(const QString &key) override { m_inner.remove(key); }

private:
    MemorySecretStore m_inner;
};

} // namespace

// Casos de borda da entrega, do histórico e do cadastro que os revisores acharam:
// redirecionamento, segredo em memória, limite da fila com tentativas, webhook apagado durante
// o envio, gatilho, reenvio de entrega em andamento, URL no histórico e nomes para os gatilhos.
class TestWebhookReliability : public QObject
{
    Q_OBJECT

private:
    QTemporaryDir dir;
    std::unique_ptr<LocalHttpServer> server;
    std::unique_ptr<QSettings> settings;
    std::unique_ptr<CountingSecretStore> secrets;
    FakeWebhookScheduler scheduler;
    InputModel *inputs = nullptr;
    WebhookController *controller = nullptr;

    QString historyFile() const { return dir.filePath(QStringLiteral("deliveries.json")); }

    QVariantMap draft(const QString &url, int retries = 1) const
    {
        return {
            {QStringLiteral("name"), QStringLiteral("Painel da igreja")},
            {QStringLiteral("url"), url},
            {QStringLiteral("events"), QStringList {QStringLiteral("stream.started")}},
            {QStringLiteral("retries"), retries},
            {QStringLiteral("secret"), Secret},
        };
    }

    void createController()
    {
        controller = new WebhookController({settings.get(), secrets.get(), inputs, &scheduler, historyFile(),
                                               [] { return QStringLiteral("Evento de domingo"); },
                                               QStringLiteral("1.4.2")},
            this);
    }

    QString stateOfNewest() const
    {
        WebhookDeliveryModel *list = controller->deliveries();
        return list->data(list->index(0), WebhookDeliveryModel::StateRole).toString();
    }

    QByteArray historyText() const
    {
        QFile file(historyFile());
        return file.open(QIODevice::ReadOnly) ? file.readAll() : QByteArray();
    }

    static WebhookDelivery delivery(const QString &webhookId, const QDateTime &when)
    {
        WebhookDelivery d;
        d.key = WebhookDelivery::newKey();
        d.webhookId = webhookId;
        d.deliveryId = WebhookEnvelope::newDeliveryId();
        d.event = QStringLiteral("stream.started");
        d.createdAt = when;
        d.body = QByteArrayLiteral("{\"ok\":true}");
        return d;
    }

private slots:
    void init()
    {
        scheduler.tasks.clear();
        server = std::make_unique<LocalHttpServer>();
        QVERIFY(server->isListening());
        QFile::remove(dir.filePath(QStringLiteral("settings.ini")));
        QFile::remove(historyFile());
        settings = std::make_unique<QSettings>(dir.filePath(QStringLiteral("settings.ini")), QSettings::IniFormat);
        secrets = std::make_unique<CountingSecretStore>();
        inputs = new InputModel(this);
        inputs->setInputs(makeDemoProject().inputs);
        createController();
    }

    void cleanup()
    {
        delete controller;
        delete inputs;
        settings.reset();
        secrets.reset();
        server.reset();
    }

    // Num 301/302/303 o Qt repetiria o pedido como GET sem corpo, e o 200 do destino diria
    // "entregue". Nenhum 3xx é seguido: é falha, com o destino na mensagem.
    void redirectIsAFailure_data()
    {
        QTest::addColumn<int>("status");
        for (int status : {301, 302, 303, 307, 308})
            QTest::newRow(QByteArray::number(status).constData()) << status;
    }

    void redirectIsAFailure()
    {
        QFETCH(int, status);
        server->status = status;
        server->redirectTo = QUrl(QStringLiteral("/landing"));
        server->statusFor.insert("/landing", 200);
        WebhookSender sender;
        WebhookResponse result;
        bool done = false;
        sender.send({"POST", QUrl(server->url()), JsonHeader, "{}", 2000}, [&](const WebhookResponse &response) {
            result = response;
            done = true;
        });
        QTRY_VERIFY_WITH_TIMEOUT(done, NetworkWaitMs);
        QCOMPARE(result.statusCode, status);
        QVERIFY(!result.succeeded());
        QVERIFY(result.error.contains(QStringLiteral("/landing")));
        QTest::qWait(SettleMs);
        QCOMPARE(server->requests.size(), 1);
    }

    void secretIsReadOnceNotPerDelivery()
    {
        const QString id = controller->add(draft(server->url()));
        delete controller;
        secrets->secretReads = 0;
        createController(); // como ao abrir o 4clip: lê os segredos agora
        const int readsAtStartup = secrets->secretReads;
        QCOMPARE(readsAtStartup, 1);
        for (int i = 1; i <= 3; ++i) {
            controller->publish(QStringLiteral("stream.started"), {});
            QTRY_COMPARE_WITH_TIMEOUT(server->requests.size(), i, NetworkWaitMs);
        }
        QCOMPARE(secrets->secretReads, readsAtStartup);
        QCOMPARE(QString::fromLatin1(server->requests.last().headers.value("x-fourclip-signature")),
            WebhookEnvelope::signature(server->requests.last().body, Secret));
        // Segredo trocado: o próximo envio já usa o novo, ainda sem ler o cofre.
        const QString fresh = controller->regenerateSecret(id);
        controller->publish(QStringLiteral("stream.started"), {});
        QTRY_COMPARE_WITH_TIMEOUT(server->requests.size(), 4, NetworkWaitMs);
        QCOMPARE(QString::fromLatin1(server->requests.last().headers.value("x-fourclip-signature")),
            WebhookEnvelope::signature(server->requests.last().body, fresh));
        QCOMPARE(secrets->secretReads, readsAtStartup);
    }

    // Servidor recusando na hora e 5 tentativas: quase tudo espera nova tentativa. A espera
    // conta para o limite de 100, junto com a fila.
    void waitingForRetryCountsTowardsTheLimit()
    {
        server->status = 500;
        QLoggingCategory::setFilterRules(QStringLiteral("fourclip.webhooks.warning=false")); // um aviso por descarte
        const auto restoreLogs = qScopeGuard([] { QLoggingCategory::setFilterRules({}); });
        WebhookSender sender;
        Webhook hook;
        hook.id = QStringLiteral("wh_fila");
        hook.url = server->url();
        hook.retries = 5;
        WebhookDispatcher dispatcher({&sender, &scheduler, [&hook](const QString &) { return std::optional(hook); },
            [](const QString &) { return Secret; }, {}});
        const int total = WebhookDispatcher::MaxPending + 10;
        int sent = 0;
        int answered = 0;
        int droppedUnsent = 0;
        connect(&dispatcher, &WebhookDispatcher::updated, this, [&](const WebhookDelivery &d) {
            if (d.state == WebhookDelivery::State::Pending && d.attempts > 0)
                ++sent;
            else if (d.state == WebhookDelivery::State::Dropped && d.attempts == 0)
                ++droppedUnsent;
            else if (d.state != WebhookDelivery::State::Dropped && d.state != WebhookDelivery::State::Pending)
                ++answered; // nova tentativa agendada ou fim (a mesma entrega pode sair depois por fila cheia)
        });
        const QDateTime start(QDate(2026, 11, 15), QTime(10, 0));
        for (int i = 0; i < total; ++i)
            dispatcher.enqueue(delivery(hook.id, start.addMSecs(i)));
        QTRY_VERIFY_WITH_TIMEOUT(sent > 0 && sent == answered && sent + droppedUnsent == total, NetworkWaitMs * 4);
        QCOMPARE(dispatcher.pendingCount(hook.id), WebhookDispatcher::MaxPending);
        QVERIFY(scheduler.tasks.size() > WebhookDispatcher::MaxPending); // tentativas agendadas
        // As tentativas de quem saiu não voltam: rodar a agenda não passa do limite.
        server->status = 200;
        while (scheduler.runNext() >= 0)
            QVERIFY(dispatcher.pendingCount(hook.id) <= WebhookDispatcher::MaxPending);
        dispatcher.cancel(hook.id);
    }

    void removingDuringSendForgetsTheResult()
    {
        server->hang = true;
        const QString id = controller->add(draft(server->url()));
        controller->publish(QStringLiteral("stream.started"), {});
        QTRY_COMPARE_WITH_TIMEOUT(server->requests.size(), 1, NetworkWaitMs);
        controller->remove(id);
        server->hang = false;
        server->release();
        QTest::qWait(SettleMs);
        QVERIFY(!historyText().contains(id.toUtf8()));
        QVERIFY(!controller->contains(id));
    }

    void triggerSendsEvenWithoutSubscribingButNotWhenPaused()
    {
        const QString id = controller->add(draft(server->url()));
        QVERIFY(controller->sendTrigger(id, 1, Trigger::When::OffAir));
        QTRY_COMPARE_WITH_TIMEOUT(server->requests.size(), 1, NetworkWaitMs);
        const QJsonObject body = QJsonDocument::fromJson(server->requests.first().body).object();
        QCOMPARE(body.value(QStringLiteral("event")).toString(), QStringLiteral("trigger.fired"));
        const QJsonObject data = body.value(QStringLiteral("data")).toObject();
        QCOMPARE(data.value(QStringLiteral("when")).toString(), QStringLiteral("offAir"));
        QCOMPARE(data.value(QStringLiteral("input")).toObject().value(QStringLiteral("id")).toInt(), 1);
        QCOMPARE(data.value(QStringLiteral("input")).toObject().value(QStringLiteral("name")).toString(),
            inputs->find(1)->name);
        controller->setActive(id, false);
        QVERIFY(!controller->sendTrigger(id, 1, Trigger::When::OnAir));
        QVERIFY(!controller->sendTrigger(QStringLiteral("wh_nao_existe"), 1, Trigger::When::OnAir));
        QTest::qWait(SettleMs);
        QCOMPARE(server->requests.size(), 1);
    }

    // Reenviar uma entrega que ainda vai sair mandaria dois pedidos com o mesmo X-4clip-Delivery.
    void resendWaitsUntilTheDeliveryIsFinished()
    {
        server->hang = true;
        controller->add(draft(server->url()));
        controller->publish(QStringLiteral("stream.started"), {});
        QTRY_COMPARE_WITH_TIMEOUT(server->requests.size(), 1, NetworkWaitMs);
        WebhookDeliveryModel *list = controller->deliveries();
        const QString key = list->data(list->index(0), WebhookDeliveryModel::DeliveryKeyRole).toString();
        QCOMPARE(stateOfNewest(), QStringLiteral("pending"));
        QVERIFY(!list->data(list->index(0), WebhookDeliveryModel::ResendableRole).toBool());
        QVERIFY(!controller->resend(key));
        server->hang = false;
        server->release();
        QTRY_COMPARE_WITH_TIMEOUT(stateOfNewest(), QStringLiteral("delivered"), NetworkWaitMs);
        QVERIFY(list->data(list->index(0), WebhookDeliveryModel::ResendableRole).toBool());
        QVERIFY(controller->resend(key));
        QTRY_COMPARE_WITH_TIMEOUT(server->requests.size(), 2, NetworkWaitMs);
    }

    void urlQueryStaysOutOfTheHistory()
    {
        const QString id = controller->add(draft(server->url(QStringLiteral("/hook?token=abc123"))));
        QVERIFY(!id.isEmpty());
        controller->publish(QStringLiteral("stream.started"), {});
        QTRY_COMPARE_WITH_TIMEOUT(stateOfNewest(), QStringLiteral("delivered"), NetworkWaitMs);
        QCOMPARE(server->requests.first().path, QByteArray("/hook?token=abc123"));
        WebhookDeliveryModel *list = controller->deliveries();
        const QString headers = list->data(list->index(0), WebhookDeliveryModel::HeadersRole).toString();
        QVERIFY(headers.startsWith(QStringLiteral("POST ") + server->url() + QStringLiteral("?")));
        QVERIFY(!headers.contains(QStringLiteral("abc123")));
        QVERIFY(!historyText().isEmpty());
        QVERIFY(!historyText().contains("abc123"));
        QVERIFY(controller->add(draft(QStringLiteral("https://midia:senha@painel.exemplo/x"))).isEmpty());
    }

    void namesFollowCreateRenameAndRemove()
    {
        QSignalSpy changed(controller, &WebhookController::namesChanged);
        const QString id = controller->add(draft(server->url()));
        QCOMPARE(changed.size(), 1);
        QVariantMap renamed = draft(server->url());
        renamed.insert(QStringLiteral("name"), QStringLiteral("Telão do saguão"));
        QVERIFY(controller->update(id, renamed));
        QCOMPARE(changed.size(), 2);
        QCOMPARE(controller->names().value(id).toString(), QStringLiteral("Telão do saguão"));
        controller->setActive(id, false);
        QVERIFY(controller->update(id, renamed));
        QCOMPARE(changed.size(), 2);
        controller->remove(id);
        QCOMPARE(changed.size(), 3);
        QVERIFY(controller->names().isEmpty());
    }

    void deliveryListDoesNotBringBackAnOldRetry()
    {
        WebhookDeliveryModel model([] { return QDateTime(QDate(2026, 11, 15), QTime(12, 0)); });
        model.show(QStringLiteral("wh_a"), {});
        const QDateTime start(QDate(2026, 11, 15), QTime(9, 0));
        WebhookDelivery old = delivery(QStringLiteral("wh_a"), start);
        old.state = WebhookDelivery::State::Retrying;
        model.put(old, DeliveryHistory::MaxPerWebhook);
        for (int i = 1; i <= DeliveryHistory::MaxPerWebhook; ++i)
            model.put(delivery(QStringLiteral("wh_a"), start.addSecs(i)), DeliveryHistory::MaxPerWebhook);
        old.state = WebhookDelivery::State::Failed;
        model.put(old, DeliveryHistory::MaxPerWebhook);
        QCOMPARE(model.count(), DeliveryHistory::MaxPerWebhook);
        for (int row = 0; row < model.count(); ++row)
            QVERIFY(model.data(model.index(row), WebhookDeliveryModel::DeliveryKeyRole).toString() != old.key);
    }
};

QTEST_GUILESS_MAIN(TestWebhookReliability)
#include "tst_webhookreliability.moc"

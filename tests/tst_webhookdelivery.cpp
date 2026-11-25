#include "InputModel.h"
#include "MemorySecretStore.h"
#include "TrainingMode.h"
#include "WebhookController.h"
#include "WebhookDeliveryModel.h"
#include "WebhookDispatcher.h"
#include "WebhookEnvelope.h"
#include "WebhookModel.h"
#include "WebhookSender.h"
#include "WebhookTestSupport.h"

#include <QFile>
#include <QJsonDocument>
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
const QString Secret = QStringLiteral("whsec_teste");
const QList<QPair<QByteArray, QByteArray>> JsonHeader {{"Content-Type", "application/json"}};

} // namespace

// Entrega de verdade contra um servidor HTTP local (127.0.0.1): envio, assinatura, código,
// tempo limite, tentativas (agenda falsa), fila, pausa automática, teste, reenvio e cadastro.
class TestWebhookDelivery : public QObject
{
    Q_OBJECT

private:
    QTemporaryDir dir;
    std::unique_ptr<LocalHttpServer> server;
    std::unique_ptr<QSettings> settings;
    MemorySecretStore secrets;
    FakeWebhookScheduler scheduler;
    InputModel *inputs = nullptr;
    WebhookController *controller = nullptr;

    QVariantMap draft(const QString &url, int retries = 1) const
    {
        return {
            {QStringLiteral("name"), QStringLiteral("Painel da igreja")},
            {QStringLiteral("url"), url},
            {QStringLiteral("events"), QStringList {QStringLiteral("stream.started")}},
            {QStringLiteral("retries"), retries},
            {QStringLiteral("secret"), Secret},
            {QStringLiteral("headers"),
                QVariantList {QVariantMap {{QStringLiteral("name"), QStringLiteral("Authorization")},
                    {QStringLiteral("value"), QStringLiteral("Bearer segredo-do-painel")}}}},
        };
    }

    void createController()
    {
        controller = new WebhookController(
            {settings.get(), &secrets, inputs, &scheduler, dir.filePath(QStringLiteral("deliveries.json")),
                [] { return QStringLiteral("Evento de domingo"); }, QStringLiteral("1.4.2")},
            this);
    }

    // Uma entrega simples para o dispatcher, sem controlador.
    static WebhookDelivery delivery(const QString &webhookId)
    {
        WebhookDelivery d;
        d.key = WebhookDelivery::newKey();
        d.webhookId = webhookId;
        d.deliveryId = WebhookEnvelope::newDeliveryId();
        d.event = QStringLiteral("stream.started");
        d.createdAt = QDateTime::currentDateTime();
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
        QFile::remove(dir.filePath(QStringLiteral("deliveries.json")));
        settings = std::make_unique<QSettings>(dir.filePath(QStringLiteral("settings.ini")), QSettings::IniFormat);
        inputs = new InputModel(this);
        createController();
    }

    void cleanup()
    {
        delete controller;
        delete inputs;
        settings.reset();
        server.reset();
    }

    void senderReportsSuccessAndCapsTheResponse()
    {
        server->body = QByteArray(10 * 1024, 'x');
        WebhookSender sender;
        WebhookResponse result;
        bool done = false;
        sender.send({"POST", QUrl(server->url()), JsonHeader, "{}", 2000}, [&](const WebhookResponse &response) {
            result = response;
            done = true;
        });
        QTRY_VERIFY_WITH_TIMEOUT(done, NetworkWaitMs);
        QCOMPARE(result.statusCode, 200);
        QVERIFY(result.succeeded());
        QCOMPARE(result.body.size(), WebhookSender::MaxResponseBytes);
    }

    void senderTimesOut()
    {
        server->hang = true;
        WebhookSender sender;
        WebhookResponse result;
        bool done = false;
        sender.send({"POST", QUrl(server->url()), JsonHeader, "{}", 200}, [&](const WebhookResponse &response) {
            result = response;
            done = true;
        });
        QTRY_VERIFY_WITH_TIMEOUT(done, NetworkWaitMs);
        QVERIFY(result.timedOut);
        QCOMPARE(result.statusCode, 0);
        QVERIFY(!result.succeeded());
    }

    void senderDoesNotFollowRedirectToAnotherHost()
    {
        LocalHttpServer other;
        server->status = 307;
        server->redirectTo = QUrl(QStringLiteral("http://localhost:%1/roubado").arg(other.port()));
        WebhookSender sender;
        WebhookResponse result;
        bool done = false;
        sender.send({"POST", QUrl(server->url()), JsonHeader, "{}", 2000}, [&](const WebhookResponse &response) {
            result = response;
            done = true;
        });
        QTRY_VERIFY_WITH_TIMEOUT(done, NetworkWaitMs);
        QVERIFY(!result.succeeded());
        QCOMPARE(other.requests.size(), 0);
    }

    void deliveryIsSignedWithTheExactBody()
    {
        const QString id = controller->add(draft(server->url()));
        QVERIFY(!id.isEmpty());
        controller->publish(QStringLiteral("stream.started"), {{QStringLiteral("fps"), 30}});
        QTRY_COMPARE_WITH_TIMEOUT(server->requests.size(), 1, NetworkWaitMs);
        const LocalHttpServer::Request request = server->requests.first();
        QCOMPARE(request.method, QByteArray("POST"));
        QCOMPARE(request.headers.value("content-type"), QByteArray("application/json"));
        QCOMPARE(request.headers.value("user-agent"), QByteArray("4clip/1.4.2"));
        QCOMPARE(request.headers.value("x-fourclip-event"), QByteArray("stream.started"));
        QCOMPARE(request.headers.value("authorization"), QByteArray("Bearer segredo-do-painel"));
        QCOMPARE(QString::fromLatin1(request.headers.value("x-fourclip-signature")),
            WebhookEnvelope::signature(request.body, Secret));
        const QJsonObject body = QJsonDocument::fromJson(request.body).object();
        QCOMPARE(body.value(QStringLiteral("event")).toString(), QStringLiteral("stream.started"));
        QCOMPARE(body.value(QStringLiteral("project")).toString(), QStringLiteral("Evento de domingo"));
        QCOMPARE(
            body.value(QStringLiteral("id")).toString(), QString::fromLatin1(request.headers.value("x-fourclip-delivery")));
        QCOMPARE(body.value(QStringLiteral("data")).toObject().value(QStringLiteral("fps")).toInt(), 30);
    }

    void historyShowsMaskedHeadersAndTheResult()
    {
        const QString id = controller->add(draft(server->url()));
        controller->publish(QStringLiteral("stream.started"), {});
        WebhookDeliveryModel *list = controller->deliveries();
        QTRY_COMPARE_WITH_TIMEOUT(list->data(list->index(0), WebhookDeliveryModel::StateRole).toString(),
            QStringLiteral("delivered"), NetworkWaitMs);
        const QString headers = list->data(list->index(0), WebhookDeliveryModel::HeadersRole).toString();
        QVERIFY(headers.startsWith(QStringLiteral("POST ") + server->url()));
        QVERIFY(!headers.contains(QStringLiteral("segredo-do-painel")));
        QVERIFY(!headers.contains(WebhookEnvelope::signature(server->requests.first().body, Secret)));
        QCOMPARE(list->data(list->index(0), WebhookDeliveryModel::CodeRole).toInt(), 200);
        QCOMPARE(controller->hooks()->data(controller->hooks()->index(0), WebhookModel::LastCodeRole).toInt(), 200);
        QCOMPARE(controller->hooks()->data(controller->hooks()->index(0), WebhookModel::StatusRole).toString(),
            QStringLiteral("active"));
        // Persistido: outro controlador lê o mesmo histórico.
        delete controller;
        createController();
        controller->setSelectedId(id);
        QCOMPARE(controller->deliveries()->count(), 1);
    }

    void onlySubscribedActiveWebhooksReceive()
    {
        const QString id = controller->add(draft(server->url()));
        controller->publish(QStringLiteral("input.program"), {});
        controller->setActive(id, false);
        controller->publish(QStringLiteral("stream.started"), {});
        QTest::qWait(200);
        QCOMPARE(server->requests.size(), 0);
    }

    // Modo treino (tour): nenhum evento sai; ao sair dele, voltam a sair.
    void trainingModeHoldsEveryEvent()
    {
        TrainingMode training;
        controller->setTrainingMode(&training);
        controller->add(draft(server->url()));
        training.setActive(true);
        controller->publish(QStringLiteral("stream.started"), {});
        QTest::qWait(200);
        QCOMPARE(server->requests.size(), 0);

        training.setActive(false);
        controller->publish(QStringLiteral("stream.started"), {});
        QTRY_COMPARE_WITH_TIMEOUT(server->requests.size(), 1, NetworkWaitMs);
    }

    void retriesWithGrowingInterval()
    {
        server->status = 500;
        controller->add(draft(server->url(), 3));
        controller->publish(QStringLiteral("stream.started"), {});
        QTRY_COMPARE_WITH_TIMEOUT(scheduler.tasks.size(), 1, NetworkWaitMs);
        QCOMPARE(server->requests.size(), 1);
        QCOMPARE(scheduler.runNext(), 10000);
        QTRY_COMPARE_WITH_TIMEOUT(scheduler.tasks.size(), 1, NetworkWaitMs);
        QCOMPARE(server->requests.size(), 2);
        QCOMPARE(scheduler.runNext(), 30000);
        WebhookDeliveryModel *list = controller->deliveries();
        QTRY_COMPARE_WITH_TIMEOUT(list->data(list->index(0), WebhookDeliveryModel::StateRole).toString(),
            QStringLiteral("failed"), NetworkWaitMs);
        QCOMPARE(server->requests.size(), 3);
        QCOMPARE(list->data(list->index(0), WebhookDeliveryModel::AttemptsRole).toInt(), 3);
        QCOMPARE(list->data(list->index(0), WebhookDeliveryModel::CodeRole).toInt(), 500);
        QVERIFY(scheduler.tasks.isEmpty());
        QCOMPARE(controller->hooks()->data(controller->hooks()->index(0), WebhookModel::StatusRole).toString(),
            QStringLiteral("failing"));
    }

    void fixedIntervalIsAlways10Seconds()
    {
        server->status = 503;
        QVariantMap fixed = draft(server->url(), 3);
        fixed.insert(QStringLiteral("backoff"), QStringLiteral("fixed"));
        controller->add(fixed);
        controller->publish(QStringLiteral("stream.started"), {});
        QTRY_COMPARE_WITH_TIMEOUT(scheduler.tasks.size(), 1, NetworkWaitMs);
        QCOMPARE(scheduler.runNext(), 10000);
        QTRY_COMPARE_WITH_TIMEOUT(scheduler.tasks.size(), 1, NetworkWaitMs);
        QCOMPARE(scheduler.runNext(), 10000);
    }

    void pausesAfterThreeFailedDeliveries()
    {
        server->status = 500;
        const QString id = controller->add(draft(server->url(), 1));
        QSignalSpy selected(controller, &WebhookController::selectedChanged);
        for (int i = 1; i <= 2; ++i) {
            controller->publish(QStringLiteral("stream.started"), {});
            QTRY_COMPARE_WITH_TIMEOUT(server->requests.size(), i, NetworkWaitMs);
        }
        QTRY_COMPARE_WITH_TIMEOUT(
            controller->hooks()->data(controller->hooks()->index(0), WebhookModel::FailingRole).toBool(), true,
            NetworkWaitMs);
        QVERIFY(controller->hooks()->find(id)->active);
        controller->publish(QStringLiteral("stream.started"), {});
        QTRY_VERIFY_WITH_TIMEOUT(!controller->hooks()->find(id)->active, NetworkWaitMs);
        QVERIFY(controller->hooks()->find(id)->autoPaused);
        QVERIFY(controller->selected().value(QStringLiteral("autoPaused")).toBool());
        QVERIFY(!selected.isEmpty());
        // Reativar tira o aviso e zera a contagem.
        controller->setActive(id, true);
        QVERIFY(!controller->hooks()->find(id)->autoPaused);
        server->status = 200;
        controller->publish(QStringLiteral("stream.started"), {});
        QTRY_COMPARE_WITH_TIMEOUT(server->requests.size(), 4, NetworkWaitMs);
        QVERIFY(controller->hooks()->find(id)->active);
    }

    void successResetsTheFailureCount()
    {
        server->status = 500;
        const QString id = controller->add(draft(server->url(), 1));
        for (int i = 1; i <= 2; ++i) {
            controller->publish(QStringLiteral("stream.started"), {});
            QTRY_COMPARE_WITH_TIMEOUT(server->requests.size(), i, NetworkWaitMs);
        }
        server->status = 204;
        controller->publish(QStringLiteral("stream.started"), {});
        QTRY_COMPARE_WITH_TIMEOUT(server->requests.size(), 3, NetworkWaitMs);
        server->status = 500;
        for (int i = 4; i <= 5; ++i) {
            controller->publish(QStringLiteral("stream.started"), {});
            QTRY_COMPARE_WITH_TIMEOUT(server->requests.size(), i, NetworkWaitMs);
        }
        QTest::qWait(100);
        QVERIFY(controller->hooks()->find(id)->active);
    }

    void autoPauseOffKeepsSending()
    {
        server->status = 500;
        QVariantMap noPause = draft(server->url(), 1);
        noPause.insert(QStringLiteral("autoPause"), false);
        const QString id = controller->add(noPause);
        for (int i = 1; i <= 4; ++i) {
            controller->publish(QStringLiteral("stream.started"), {});
            QTRY_COMPARE_WITH_TIMEOUT(server->requests.size(), i, NetworkWaitMs);
        }
        QTest::qWait(100);
        QVERIFY(controller->hooks()->find(id)->active);
    }

    void queueDropsTheOldestAbove100()
    {
        server->hang = true;
        WebhookSender sender;
        Webhook hook;
        hook.id = QStringLiteral("wh_fila");
        hook.url = server->url();
        hook.timeoutSeconds = 10;
        WebhookDispatcher dispatcher({&sender, &scheduler, [&hook](const QString &) { return std::optional(hook); },
            [](const QString &) { return Secret; }, {}});
        QList<WebhookDelivery> dropped;
        connect(&dispatcher, &WebhookDispatcher::updated, this, [&dropped](const WebhookDelivery &d) {
            if (d.state == WebhookDelivery::State::Dropped)
                dropped.append(d);
        });
        QList<QString> keys;
        for (int i = 0; i < WebhookDispatcher::MaxPending + 2; ++i) {
            WebhookDelivery d = delivery(hook.id);
            keys.append(d.key);
            dispatcher.enqueue(d);
        }
        QCOMPARE(dispatcher.pendingCount(hook.id), WebhookDispatcher::MaxPending);
        QCOMPARE(dropped.size(), 1);
        QCOMPARE(dropped.first().key, keys.at(1)); // a primeira já estava sendo enviada
        dispatcher.cancel(hook.id);
        QCOMPARE(dispatcher.pendingCount(hook.id), 0);
        QCOMPARE(dropped.size(), WebhookDispatcher::MaxPending + 1);
    }

    void pausingDropsScheduledRetries()
    {
        server->status = 500;
        const QString id = controller->add(draft(server->url(), 3));
        controller->publish(QStringLiteral("stream.started"), {});
        QTRY_COMPARE_WITH_TIMEOUT(scheduler.tasks.size(), 1, NetworkWaitMs);
        controller->setActive(id, false);
        scheduler.runNext();
        QTest::qWait(100);
        QCOMPARE(server->requests.size(), 1);
        WebhookDeliveryModel *list = controller->deliveries();
        QCOMPARE(list->data(list->index(0), WebhookDeliveryModel::StateRole).toString(), QStringLiteral("dropped"));
    }

    void sendTestWorksEvenWhenPaused()
    {
        const QString id = controller->add(draft(server->url()));
        controller->setActive(id, false);
        QSignalSpy result(controller, &WebhookController::testFinished);
        QVERIFY(controller->sendTest(id));
        QTRY_COMPARE_WITH_TIMEOUT(result.size(), 1, NetworkWaitMs);
        QCOMPARE(result.first().at(0).toString(), id);
        QVERIFY(result.first().at(1).toBool());
        QCOMPARE(
            QJsonDocument::fromJson(server->requests.first().body).object().value(QStringLiteral("event")).toString(),
            QStringLiteral("test"));
        QCOMPARE(controller->deliveries()->count(), 1);
    }

    void draftTestDoesNotGoToHistory()
    {
        QSignalSpy result(controller, &WebhookController::testFinished);
        QVERIFY(controller->sendDraftTest(draft(server->url())));
        QTRY_COMPARE_WITH_TIMEOUT(result.size(), 1, NetworkWaitMs);
        QVERIFY(result.first().at(0).toString().isEmpty());
        QCOMPARE(QString::fromLatin1(server->requests.first().headers.value("x-fourclip-signature")),
            WebhookEnvelope::signature(server->requests.first().body, Secret));
        QVERIFY(!controller->sendDraftTest(draft(QStringLiteral("ftp://x"))));
    }

    void resendKeepsTheBodyAndDeliveryId()
    {
        const QString id = controller->add(draft(server->url()));
        controller->publish(QStringLiteral("stream.started"), {});
        WebhookDeliveryModel *list = controller->deliveries();
        QTRY_COMPARE_WITH_TIMEOUT(list->data(list->index(0), WebhookDeliveryModel::StateRole).toString(),
            QStringLiteral("delivered"), NetworkWaitMs);
        const QString key = list->data(list->index(0), WebhookDeliveryModel::DeliveryKeyRole).toString();
        QVERIFY(controller->resend(key));
        QTRY_COMPARE_WITH_TIMEOUT(server->requests.size(), 2, NetworkWaitMs);
        QCOMPARE(server->requests.at(1).body, server->requests.at(0).body);
        QCOMPARE(server->requests.at(1).headers.value("x-fourclip-delivery"),
            server->requests.at(0).headers.value("x-fourclip-delivery"));
        QCOMPARE(list->count(), 2);
        QCOMPARE(list->data(list->index(0), WebhookDeliveryModel::KindRole).toString(), QStringLiteral("redelivery"));
        QVERIFY(!controller->resend(QStringLiteral("nao-existe")));
        Q_UNUSED(id)
    }

    void secretsStayOutOfTheSettingsFile()
    {
        const QString id = controller->add(draft(server->url()));
        settings->sync();
        QFile file(settings->fileName());
        QVERIFY(file.open(QIODevice::ReadOnly));
        const QByteArray ini = file.readAll();
        QVERIFY(ini.contains("Painel da igreja"));
        QVERIFY(!ini.contains("segredo-do-painel"));
        QVERIFY(!ini.contains(Secret.toUtf8()));
        QCOMPARE(secrets.read(QStringLiteral("webhooks/%1/secret").arg(id)), Secret);
        QCOMPARE(
            secrets.read(QStringLiteral("webhooks/%1/header/0").arg(id)), QStringLiteral("Bearer segredo-do-painel"));
        // Reaberto: os valores dos cabeçalhos voltam do cofre.
        delete controller;
        createController();
        QCOMPARE(controller->webhook(id)
                     .value(QStringLiteral("headers"))
                     .toList()
                     .value(0)
                     .toMap()
                     .value(QStringLiteral("value")),
            QVariant(QStringLiteral("Bearer segredo-do-painel")));
        QVERIFY(controller->selected()
                .value(QStringLiteral("headers"))
                .toList()
                .value(0)
                .toMap()
                .value(QStringLiteral("value"))
                .isNull());
    }

    void addValidatesAndGeneratesASecret()
    {
        QVariantMap bad = draft(QStringLiteral("ftp://x"));
        QVERIFY(!controller->problem(bad).isEmpty());
        QVERIFY(controller->add(bad).isEmpty());
        QCOMPARE(controller->hooks()->count(), 0);
        QVariantMap noSecret = draft(server->url());
        noSecret.remove(QStringLiteral("secret"));
        QVERIFY(controller->problem(noSecret).isEmpty());
        const QString id = controller->add(noSecret);
        QVERIFY(controller->secret(id).startsWith(QStringLiteral("whsec_")));
        QCOMPARE(controller->selectedId(), id);
        const QString old = controller->secret(id);
        // Em variável: a ordem em que o QCOMPARE avalia os dois lados não é definida (o GCC lê o
        // segredo antes de regerar).
        const QString regenerated = controller->regenerateSecret(id);
        QCOMPARE(regenerated, controller->secret(id));
        QVERIFY(controller->secret(id) != old);
        QVERIFY(controller->blank().value(QStringLiteral("secret")).toString().startsWith(QStringLiteral("whsec_")));
    }

    void updateKeepsActiveStateAndRemoveForgetsSecrets()
    {
        const QString id = controller->add(draft(server->url()));
        controller->setActive(id, false);
        QVariantMap changed = draft(server->url(QStringLiteral("/outro")));
        changed.insert(QStringLiteral("name"), QStringLiteral("Telão do saguão"));
        changed.insert(QStringLiteral("headers"), QVariantList());
        QSignalSpy rows(controller->hooks(), &QAbstractItemModel::dataChanged);
        QVERIFY(controller->update(id, changed));
        QVERIFY(!controller->hooks()->find(id)->active);
        QCOMPARE(controller->nameOf(id), QStringLiteral("Telão do saguão"));
        QVERIFY(secrets.read(QStringLiteral("webhooks/%1/header/0").arg(id)).isEmpty());
        QCOMPARE(rows.size(), 1);
        const QList<int> roles = rows.first().at(2).value<QList<int>>();
        QVERIFY(roles.contains(WebhookModel::NameRole));
        QVERIFY(!roles.contains(WebhookModel::ActiveRole));
        QVERIFY(!controller->update(QStringLiteral("nao-existe"), changed));
        QVERIFY(!controller->update(id, draft(QStringLiteral("javascript:x"))));
        controller->remove(id);
        QVERIFY(!controller->contains(id));
        QVERIFY(controller->selectedId().isEmpty());
        QVERIFY(secrets.read(QStringLiteral("webhooks/%1/secret").arg(id)).isEmpty());
    }
};

QTEST_GUILESS_MAIN(TestWebhookDelivery)
#include "tst_webhookdelivery.moc"

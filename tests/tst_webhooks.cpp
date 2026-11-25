#include "DeliveryHistory.h"
#include "EventName.h"
#include "PerformanceAlarm.h"
#include "Webhook.h"
#include "WebhookCatalog.h"
#include "WebhookEnvelope.h"
#include "WebhookEvents.h"
#include "WebhookSecrets.h"

#include <QJsonDocument>
#include <QRegularExpression>
#include <QSet>
#include <QTemporaryDir>
#include <QTest>

using namespace fourclip;

// Domínio dos webhooks, sem rede: validação, mapa, envelope, assinatura, catálogo,
// histórico e o alarme de desempenho.
class TestWebhooks : public QObject
{
    Q_OBJECT

private:
    static QVariantMap validMap()
    {
        return {
            {QStringLiteral("name"), QStringLiteral("Painel da igreja")},
            {QStringLiteral("url"), QStringLiteral("https://painel.exemplo/api/eventos")},
            {QStringLiteral("events"), QStringList {QStringLiteral("stream.started"), QStringLiteral("input.program")}},
        };
    }

    static WebhookDelivery delivery(const QString &webhookId, const QDateTime &when)
    {
        WebhookDelivery d;
        d.key = WebhookDelivery::newKey();
        d.webhookId = webhookId;
        d.deliveryId = WebhookEnvelope::newDeliveryId();
        d.event = QStringLiteral("stream.started");
        d.createdAt = when;
        d.state = WebhookDelivery::State::Delivered;
        d.statusCode = 200;
        d.body = QByteArrayLiteral("{}");
        return d;
    }

private slots:
    void defaultsMatchTheMockup()
    {
        const Webhook hook = Webhook::fromMap(validMap());
        QCOMPARE(hook.method, Webhook::Method::Post);
        QCOMPARE(hook.retries, 3);
        QCOMPARE(hook.backoff, Webhook::Backoff::Growing);
        QCOMPARE(hook.timeoutSeconds, 5);
        QVERIFY(hook.autoPause);
        QVERIFY(hook.active);
        QCOMPARE(hook.problem(), Webhook::Problem::None);
    }

    void mapRoundTrip()
    {
        QVariantMap map = validMap();
        map.insert(QStringLiteral("id"), QStringLiteral("wh_1"));
        map.insert(QStringLiteral("method"), QStringLiteral("PUT"));
        map.insert(QStringLiteral("retries"), 5);
        map.insert(QStringLiteral("backoff"), QStringLiteral("fixed"));
        map.insert(QStringLiteral("timeoutSeconds"), 10);
        map.insert(QStringLiteral("autoPause"), false);
        map.insert(QStringLiteral("headers"),
            QVariantList {QVariantMap {{QStringLiteral("name"), QStringLiteral("Authorization")},
                {QStringLiteral("value"), QStringLiteral("Bearer abc")}}});
        const Webhook hook = Webhook::fromMap(map);
        QCOMPARE(Webhook::fromMap(hook.toMap()), hook);
        QCOMPARE(hook.method, Webhook::Method::Put);
        QCOMPARE(hook.headers.value(0).value, QStringLiteral("Bearer abc"));
    }

    void choicesOutsideTheOptionsFallBack()
    {
        QVariantMap map = validMap();
        map.insert(QStringLiteral("retries"), 4);
        map.insert(QStringLiteral("timeoutSeconds"), 60);
        map.insert(QStringLiteral("method"), QStringLiteral("DELETE"));
        const Webhook hook = Webhook::fromMap(map);
        QCOMPARE(hook.retries, Webhook::DefaultRetries);
        QCOMPARE(hook.timeoutSeconds, Webhook::DefaultTimeoutSeconds);
        QCOMPARE(hook.method, Webhook::Method::Post);
    }

    // Nome com cara de evento de plugin fica (o plugin pode estar só desativado): quem diz se
    // ele existe agora é o WebhookCatalog. Nome inválido (EventName), "test" e repetido saem.
    void invalidAndRepeatedEventsAreDropped()
    {
        QVariantMap map = validMap();
        map.insert(QStringLiteral("events"),
            QStringList {QStringLiteral("stream.started"), QStringLiteral("Nada Disso"), WebhookEvents::TestEvent,
                WebhookEvents::TriggerEvent, QStringLiteral("hymn.changed"), QStringLiteral("stream.started"),
                QString(EventName::MaxLength, QLatin1Char('a')) + QStringLiteral(".b")}); // longo demais
        QCOMPARE(Webhook::fromMap(map).events,
            (QStringList {QStringLiteral("stream.started"), QStringLiteral("hymn.changed")}));
    }

    void invalidDrafts_data()
    {
        QTest::addColumn<QString>("key");
        QTest::addColumn<QVariant>("value");
        QTest::addColumn<int>("problem");
        const auto header = [](const QString &name, const QString &value) {
            return QVariant(
                QVariantList {QVariantMap {{QStringLiteral("name"), name}, {QStringLiteral("value"), value}}});
        };
        QTest::newRow("sem nome") << "name" << QVariant(QStringLiteral("  ")) << int(Webhook::Problem::MissingName);
        QTest::newRow("ftp") << "url" << QVariant(QStringLiteral("ftp://servidor/x"))
                             << int(Webhook::Problem::InvalidUrl);
        QTest::newRow("javascript") << "url" << QVariant(QStringLiteral("javascript:alert(1)"))
                                    << int(Webhook::Problem::InvalidUrl);
        QTest::newRow("sem host") << "url" << QVariant(QStringLiteral("https://")) << int(Webhook::Problem::InvalidUrl);
        QTest::newRow("url com quebra") << "url" << QVariant(QStringLiteral("https://a.b/x\r\nX: y"))
                                        << int(Webhook::Problem::InvalidUrl);
        QTest::newRow("usuário e senha na URL")
            << "url" << QVariant(QStringLiteral("https://midia:senha@painel.exemplo/x"))
            << int(Webhook::Problem::CredentialsInUrl);
        QTest::newRow("sem eventos") << "events" << QVariant(QStringList()) << int(Webhook::Problem::NoEvents);
        QTest::newRow("CR/LF no valor") << "headers" << header(QStringLiteral("X-Igreja"), QStringLiteral("a\r\nb: c"))
                                        << int(Webhook::Problem::InvalidHeader);
        QTest::newRow("espaço no nome") << "headers" << header(QStringLiteral("Meu Token"), QStringLiteral("x"))
                                        << int(Webhook::Problem::InvalidHeader);
        QTest::newRow("Content-Type") << "headers"
                                      << header(QStringLiteral("content-type"), QStringLiteral("text/plain"))
                                      << int(Webhook::Problem::ReservedHeader);
        QTest::newRow("X-4clip-*") << "headers" << header(QStringLiteral("X-4clip-Signature"), QStringLiteral("x"))
                                  << int(Webhook::Problem::ReservedHeader);
        QTest::newRow("User-Agent") << "headers" << header(QStringLiteral("User-Agent"), QStringLiteral("x"))
                                    << int(Webhook::Problem::ReservedHeader);
    }

    void invalidDrafts()
    {
        QFETCH(QString, key);
        QFETCH(QVariant, value);
        QFETCH(int, problem);
        QVariantMap map = validMap();
        map.insert(key, value);
        QCOMPARE(int(Webhook::fromMap(map).problem()), problem);
    }

    void localNetworkAndHttpAreAccepted()
    {
        QVERIFY(Webhook::isValidUrl(QStringLiteral("http://192.168.0.42:8080/fourclip")));
        QVERIFY(Webhook::isValidUrl(QStringLiteral("https://exemplo.org/gravacoes?token=abc")));
    }

    void tooManyHeaders()
    {
        Webhook hook = Webhook::fromMap(validMap());
        for (int i = 0; i <= Webhook::MaxHeaders; ++i)
            hook.headers.append({QStringLiteral("X-Extra-%1").arg(i), QStringLiteral("v")});
        QCOMPARE(hook.problem(), Webhook::Problem::TooManyHeaders);
    }

    void retryDelays()
    {
        Webhook hook;
        QCOMPARE(hook.retryDelaySeconds(1), 10);
        QCOMPARE(hook.retryDelaySeconds(2), 30);
        QCOMPARE(hook.retryDelaySeconds(3), 90);
        QCOMPARE(hook.retryDelaySeconds(4), 90);
        hook.backoff = Webhook::Backoff::Fixed;
        QCOMPARE(hook.retryDelaySeconds(1), 10);
        QCOMPARE(hook.retryDelaySeconds(3), 10);
    }

    void catalogHasTheMockupGroups()
    {
        const QVariantList groups = WebhookCatalog().groups({});
        QStringList keys;
        int events = 0;
        for (const QVariant &group : groups) {
            keys.append(group.toMap().value(QStringLiteral("key")).toString());
            events += int(group.toMap().value(QStringLiteral("events")).toList().size());
        }
        QCOMPARE(keys,
            (QStringList {QStringLiteral("stream"), QStringLiteral("recording"), QStringLiteral("input"),
                QStringLiteral("overlay"), QStringLiteral("church"), QStringLiteral("project"),
                QStringLiteral("system")}));
        QCOMPARE(events, 23); // 20 do 4clip (com os do envio para a nuvem e os do sinal do stream) + hymn.changed, bible.changed e scoreboard.changed esperando um plugin
        QVERIFY(!WebhookEvents::isKnown(QStringLiteral("hymn.changed")));
        QVERIFY(!WebhookCatalog().isAvailable(QStringLiteral("hymn.changed")));
        QVERIFY(!WebhookCatalog().isAvailable(QStringLiteral("scoreboard.changed")));
        QVERIFY(WebhookEvents::find(QStringLiteral("stream.started"))->available());
        QVERIFY(!WebhookEvents::isKnown(WebhookEvents::TestEvent));
    }

    void everyEventHasAnExample()
    {
        for (const WebhookEventInfo &info : WebhookEvents::all())
            QVERIFY2(!WebhookEvents::example(info.name).isEmpty(), qPrintable(info.name));
        QVERIFY(!WebhookEvents::example(WebhookEvents::TestEvent).isEmpty());
        QVERIFY(!WebhookEvents::example(WebhookEvents::TriggerEvent).isEmpty());
    }

    void envelopeKeepsTheOrderAndIsValidJson()
    {
        const QDateTime when(QDate(2026, 11, 15), QTime(10, 42, 18));
        const WebhookEnvelope envelope {QStringLiteral("dlv_9f31a2"), QStringLiteral("input.program"), when,
            QStringLiteral("Evento de domingo"), QStringLiteral("1.4.2"),
            {{QStringLiteral("input"), QStringLiteral("Câmera \"Púlpito\"")}}};
        const QByteArray body = envelope.body();
        const QJsonObject json = QJsonDocument::fromJson(body).object();
        QCOMPARE(json.value(QStringLiteral("id")).toString(), QStringLiteral("dlv_9f31a2"));
        QCOMPARE(json.value(QStringLiteral("project")).toString(), QStringLiteral("Evento de domingo"));
        QCOMPARE(json.value(QStringLiteral("data")).toObject().value(QStringLiteral("input")).toString(),
            QStringLiteral("Câmera \"Púlpito\""));
        QVERIFY(body.indexOf("\"id\"") < body.indexOf("\"event\""));
        QVERIFY(body.indexOf("\"timestamp\"") < body.indexOf("\"fourclip_version\""));
        QVERIFY(body.indexOf("\"fourclip_version\"") < body.indexOf("\"data\""));
        QCOMPARE(QDateTime::fromString(json.value(QStringLiteral("timestamp")).toString(), Qt::ISODate), when);
        QVERIFY(json.value(QStringLiteral("timestamp"))
                .toString()
                .contains(QRegularExpression(QStringLiteral("([+-]\\d\\d:\\d\\d|Z)$"))));
    }

    // RFC 4231, caso 2: valor calculado fora do 4clip.
    void signatureIsHmacSha256()
    {
        QCOMPARE(WebhookEnvelope::signature(QByteArrayLiteral("what do ya want for nothing?"), QStringLiteral("Jefe")),
            QStringLiteral("sha256=5bdcc146bf60754e6a042426089575c75a003f089d2739839dec58b964ec3843"));
    }

    void idsAndSecretsAreRandomWithPrefix()
    {
        const QString secret = WebhookSecrets::generate();
        QVERIFY(secret.startsWith(QStringLiteral("whsec_")));
        QCOMPARE(secret.size(), 6 + 43); // 32 bytes em base64url sem "="
        QVERIFY(secret != WebhookSecrets::generate());
        const QString id = WebhookEnvelope::newDeliveryId();
        QVERIFY(id.startsWith(QStringLiteral("dlv_")));
        QVERIFY(id != WebhookEnvelope::newDeliveryId());
    }

    void historyKeepsTheLast50()
    {
        DeliveryHistory history;
        const QDateTime start(QDate(2026, 11, 15), QTime(9, 0));
        for (int i = 0; i < DeliveryHistory::MaxPerWebhook + 5; ++i)
            history.put(delivery(QStringLiteral("wh_a"), start.addSecs(i)));
        history.put(delivery(QStringLiteral("wh_b"), start));
        const QList<WebhookDelivery> kept = history.of(QStringLiteral("wh_a"));
        QCOMPARE(kept.size(), DeliveryHistory::MaxPerWebhook);
        QCOMPARE(kept.first().createdAt, start.addSecs(DeliveryHistory::MaxPerWebhook + 4));
        QCOMPARE(history.of(QStringLiteral("wh_b")).size(), 1);
    }

    void historyUpdatesByKey()
    {
        DeliveryHistory history;
        WebhookDelivery d = delivery(QStringLiteral("wh_a"), QDateTime::currentDateTime());
        d.state = WebhookDelivery::State::Retrying;
        history.put(d);
        d.state = WebhookDelivery::State::Failed;
        d.attempts = 3;
        history.put(d);
        QCOMPARE(history.of(QStringLiteral("wh_a")).size(), 1);
        QCOMPARE(history.find(d.key)->attempts, 3);
    }

    // Uma entrega esperando nova tentativa sai do histórico (50 novas depois dela); quando a
    // tentativa termina, ela não volta para o topo nem tira a mais nova da lista.
    void oldRetryDoesNotComeBackToTheTop()
    {
        DeliveryHistory history;
        const QDateTime start(QDate(2026, 11, 15), QTime(9, 0));
        WebhookDelivery old = delivery(QStringLiteral("wh_a"), start);
        old.state = WebhookDelivery::State::Retrying;
        history.put(old);
        for (int i = 1; i <= DeliveryHistory::MaxPerWebhook; ++i)
            history.put(delivery(QStringLiteral("wh_a"), start.addSecs(i)));
        QVERIFY(!history.find(old.key));
        old.state = WebhookDelivery::State::Failed;
        history.put(old);
        const QList<WebhookDelivery> kept = history.of(QStringLiteral("wh_a"));
        QCOMPARE(kept.size(), DeliveryHistory::MaxPerWebhook);
        QCOMPARE(kept.first().createdAt, start.addSecs(DeliveryHistory::MaxPerWebhook));
        QVERIFY(!history.find(old.key));
    }

    void historyKeepsTheEventOrder()
    {
        DeliveryHistory history;
        const QDateTime start(QDate(2026, 11, 15), QTime(9, 0));
        history.put(delivery(QStringLiteral("wh_a"), start.addSecs(10)));
        history.put(delivery(QStringLiteral("wh_a"), start));
        history.put(delivery(QStringLiteral("wh_a"), start.addSecs(5)));
        const QList<WebhookDelivery> list = history.of(QStringLiteral("wh_a"));
        QCOMPARE(list.at(0).createdAt, start.addSecs(10));
        QCOMPARE(list.at(1).createdAt, start.addSecs(5));
        QCOMPARE(list.at(2).createdAt, start);
    }

    void historyForgetsAfter7Days()
    {
        DeliveryHistory history;
        const QDateTime now(QDate(2026, 11, 15), QTime(10, 0));
        history.put(delivery(QStringLiteral("wh_a"), now.addDays(-8)));
        history.put(delivery(QStringLiteral("wh_a"), now.addDays(-6)));
        QVERIFY(history.prune(now));
        QCOMPARE(history.of(QStringLiteral("wh_a")).size(), 1);
        QVERIFY(!history.prune(now));
    }

    void historyPersists()
    {
        QTemporaryDir dir;
        const QString file = dir.filePath(QStringLiteral("webhooks/deliveries.json"));
        const QDateTime now(QDate(2026, 11, 15), QTime(10, 0));
        WebhookDelivery done = delivery(QStringLiteral("wh_a"), now.addSecs(-60));
        done.headers = {{QStringLiteral("X-4clip-Event"), QStringLiteral("stream.started")}};
        done.response = QStringLiteral("ok");
        WebhookDelivery waiting = delivery(QStringLiteral("wh_a"), now.addSecs(-30));
        waiting.state = WebhookDelivery::State::Retrying;
        {
            DeliveryHistory history(file);
            history.put(done);
            history.put(waiting);
            history.put(delivery(QStringLiteral("wh_a"), now.addDays(-9)));
            QVERIFY(history.save());
        }
        DeliveryHistory reloaded(file);
        reloaded.load(now);
        const QList<WebhookDelivery> list = reloaded.of(QStringLiteral("wh_a"));
        QCOMPARE(list.size(), 2);
        QCOMPARE(list.at(1).key, done.key);
        QCOMPARE(list.at(1).headers, done.headers);
        QCOMPARE(list.at(1).body, done.body);
        QCOMPARE(list.at(1).response, QStringLiteral("ok"));
        // Entrega pela metade quando o 4clip fechou: não volta a ser enviada.
        QCOMPARE(list.at(0).state, WebhookDelivery::State::Dropped);
    }

    void performanceAlarmNeedsThreeBadSamplesAndRearms()
    {
        PerformanceAlarm alarm;
        const PerformanceSample busy {30.0, 10.0, 95.0, 50.0, 0};
        const PerformanceSample calm {30.0, 10.0, 40.0, 50.0, 0};
        QVERIFY(!alarm.add(busy));
        QVERIFY(!alarm.add(busy));
        QVERIFY(alarm.add(busy));
        for (int i = 0; i < 10; ++i)
            QVERIFY(!alarm.add(busy)); // problema contínuo: um aviso só
        for (int i = 0; i < PerformanceAlarm::GoodSamplesToRearm - 1; ++i)
            QVERIFY(!alarm.add(calm));
        for (int i = 0; i < PerformanceAlarm::BadSamplesToWarn; ++i)
            QVERIFY(!alarm.add(busy)); // ainda não estabilizou por 1 min
        for (int i = 0; i < PerformanceAlarm::GoodSamplesToRearm; ++i)
            QVERIFY(!alarm.add(calm));
        QVERIFY(!alarm.add(busy));
        QVERIFY(!alarm.add(busy));
        QVERIFY(alarm.add(busy));
    }

    void performanceAlarmWatchesLaggedFrames()
    {
        PerformanceAlarm alarm;
        QVERIFY(!alarm.add({30.0, 10.0, 20.0, 20.0, 5}));
        QVERIFY(!alarm.add({30.0, 10.0, 20.0, 20.0, 9}));
        QVERIFY(!alarm.add({30.0, 10.0, 20.0, 20.0, 14}));
        QVERIFY(alarm.add({30.0, 10.0, 20.0, 20.0, 20}));
    }

    void ignoredSamplesRebaseTheLaggedFrames()
    {
        PerformanceAlarm alarm;
        QVERIFY(!alarm.add({30.0, 10.0, 20.0, 20.0, 5}));
        alarm.ignore({30.0, 10.0, 95.0, 20.0, 40});
        alarm.ignore({30.0, 10.0, 95.0, 20.0, 80});
        // De volta ao normal: os 75 atrasados do momento ignorado não contam.
        for (int i = 0; i < PerformanceAlarm::BadSamplesToWarn; ++i)
            QVERIFY(!alarm.add({30.0, 10.0, 20.0, 20.0, 80}));
    }
};

QTEST_GUILESS_MAIN(TestWebhooks)
#include "tst_webhooks.moc"

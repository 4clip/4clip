#include "ApiState.h"
#include "EventPlugin.h"
#include "FakeEngine.h"
#include "InputModel.h"
#include "MediaController.h"
#include "MemorySecretStore.h"
#include "OutputController.h"
#include "OverlayController.h"
#include "PluginEventBridge.h"
#include "PluginRegistry.h"
#include "RecordingController.h"
#include "StreamingController.h"
#include "SwitcherController.h"
#include "WebhookController.h"
#include "WebhookEvents.h"
#include "WebhookTestSupport.h"

#include <QJsonDocument>
#include <QSettings>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>

#include <memory>

using namespace fourclip;
using fourclip::test::EventPlugin;
using fourclip::test::FakeEngine;
using fourclip::test::FakeWebhookScheduler;
using fourclip::test::LocalHttpServer;

namespace {

constexpr int NetworkWaitMs = 5000;
const QString HymnalId = QStringLiteral("test.hymnal");
const QString Hymn = QStringLiteral("hymn.changed");
const QString Bible = QStringLiteral("bible.changed");

// {name: {available, reason, label}} dos eventos de um grupo do catálogo.
QVariantMap groupEvents(const QVariantList &catalog, const QString &key)
{
    QVariantMap result;
    for (const QVariant &group : catalog) {
        if (group.toMap().value(QStringLiteral("key")).toString() != key)
            continue;
        for (const QVariant &event : group.toMap().value(QStringLiteral("events")).toList())
            result.insert(event.toMap().value(QStringLiteral("name")).toString(), event);
    }
    return result;
}

} // namespace

// Eventos de plugin nos webhooks e na API, pelo PluginEventBridge: catálogo que acompanha os
// plugins ativos, webhook de plugin desativado que continua salvo e a entrega de hymn.changed
// a um servidor local.
class TestPluginWebhooks : public QObject
{
    Q_OBJECT

private:
    QTemporaryDir dir;
    std::unique_ptr<QSettings> settings;
    std::unique_ptr<LocalHttpServer> server;
    MemorySecretStore secrets;
    FakeWebhookScheduler scheduler;
    FakeEngine *engine = nullptr;
    InputModel *inputs = nullptr;
    SwitcherController *switcher = nullptr;
    OverlayController *overlays = nullptr;
    StreamingController *streaming = nullptr;
    RecordingController *recording = nullptr;
    OutputController *output = nullptr;
    MediaController *media = nullptr;
    ApiState *state = nullptr;
    PluginRegistry *registry = nullptr;
    WebhookController *webhooks = nullptr;
    EventPlugin *hymnal = nullptr;

    void createWebhooks()
    {
        webhooks = new WebhookController({settings.get(), &secrets, inputs, &scheduler,
                                             dir.filePath(QStringLiteral("deliveries.json")),
                                             [] { return QStringLiteral("Evento de domingo"); }, QStringLiteral("1.4.2")},
            this);
        new PluginEventBridge(registry, webhooks, state, webhooks);
    }

    void createPlugins()
    {
        PluginContext::Services services;
        services.inputs = inputs;
        services.engine = engine;
        services.secrets = &secrets;
        services.storageRoot = dir.filePath(QStringLiteral("plugins"));
        services.isReservedEvent = &WebhookEvents::isReserved; // como no AppController
        registry = new PluginRegistry(settings.get(), services, this);
        auto owned = std::make_unique<EventPlugin>(HymnalId,
            QList<plugin::Event> {EventPlugin::event(Hymn), EventPlugin::event(QStringLiteral("stream.started"))});
        hymnal = owned.get();
        registry->add(std::move(owned));
    }

    QVariantMap draft(const QStringList &events) const
    {
        return {{QStringLiteral("name"), QStringLiteral("Painel da igreja")}, {QStringLiteral("url"), server->url()},
            {QStringLiteral("events"), events}, {QStringLiteral("retries"), 1}};
    }

    QVariantMap church() const { return groupEvents(webhooks->catalog(), QStringLiteral("church")); }

private slots:
    void init()
    {
        server = std::make_unique<LocalHttpServer>();
        QVERIFY(server->isListening());
        QFile::remove(dir.filePath(QStringLiteral("deliveries.json")));
        settings = std::make_unique<QSettings>(dir.filePath(QStringLiteral("settings.ini")), QSettings::IniFormat);
        settings->clear();
        engine = new FakeEngine(this);
        inputs = new InputModel(this);
        switcher = new SwitcherController(engine, inputs, new TransitionsController(this), this);
        overlays = new OverlayController(engine, inputs, this);
        streaming = new StreamingController(&secrets, keepChosenMix, this);
        recording = new RecordingController([] { return QStringLiteral("Evento"); }, {}, keepChosenMix, this);
        output = new OutputController(engine, streaming, recording, this);
        media = new MediaController(engine, inputs, this);
        state = new ApiState({inputs, switcher, overlays, output, media}, this);
        createPlugins();
        createWebhooks();
    }

    void cleanup()
    {
        delete webhooks;
        delete registry;
        delete state;
        delete media;
        delete output;
        delete recording;
        delete streaming;
        delete overlays;
        delete switcher;
        delete inputs;
        delete engine;
        settings.reset();
        server.reset();
    }

    void churchGroupWaitsForAPlugin()
    {
        const QVariantMap events = church();
        QCOMPARE(events.keys(), (QStringList {Bible, Hymn}));
        for (const QVariant &event : events) {
            QVERIFY(!event.toMap().value(QStringLiteral("available")).toBool());
            QCOMPARE(event.toMap().value(QStringLiteral("reason")).toString(), QStringLiteral("Nenhum plugin ativo publica"));
        }
        QVERIFY(!webhooks->availableEvents().contains(Hymn));
    }

    // O Placar desligado: scoreboard.changed aparece desligado no grupo Inputs (antes sumia).
    void inputGroupWaitsForTheScoreboardPlugin()
    {
        const QVariantMap scoreboard
            = groupEvents(webhooks->catalog(), QStringLiteral("input")).value(QStringLiteral("scoreboard.changed")).toMap();
        QVERIFY(!scoreboard.isEmpty());
        QVERIFY(!scoreboard.value(QStringLiteral("available")).toBool());
        QCOMPARE(scoreboard.value(QStringLiteral("reason")).toString(), QStringLiteral("Nenhum plugin ativo publica"));
        QCOMPARE(scoreboard.value(QStringLiteral("label")).toString(), QStringLiteral("Placar mudou"));
    }

    void catalogFollowsTheActivePlugins()
    {
        QSignalSpy spy(webhooks, &WebhookController::catalogChanged);
        registry->activate(HymnalId);
        QCOMPARE(spy.size(), 1);
        const QVariantMap hymn = church().value(Hymn).toMap();
        QVERIFY(hymn.value(QStringLiteral("available")).toBool());
        QCOMPARE(hymn.value(QStringLiteral("label")).toString(), QStringLiteral("Rótulo de hymn.changed"));
        QVERIFY(!church().value(Bible).toMap().value(QStringLiteral("available")).toBool());
        QVERIFY(webhooks->availableEvents().contains(Hymn));
        QVERIFY(webhooks->examplePayload(Hymn).contains(QStringLiteral("\"number\": 15")));

        registry->deactivate(HymnalId);
        QCOMPARE(spy.size(), 2);
        QVERIFY(!church().value(Hymn).toMap().value(QStringLiteral("available")).toBool());
    }

    void pluginCannotTakeANameOfTheFourclip()
    {
        registry->activate(HymnalId);
        QCOMPARE(groupEvents(webhooks->catalog(), QStringLiteral("stream")).size(), 3); // só os do 4clip
        const QString id = webhooks->add(draft({QStringLiteral("stream.started")}));
        QVERIFY(!id.isEmpty());
        QSignalSpy api(state, &ApiState::eventOccurred);
        QVERIFY(!hymnal->publish(QStringLiteral("stream.started"), {})); // o host recusa, mesmo declarado
        QTest::qWait(100);
        QVERIFY(server->requests.isEmpty()); // mas não vira stream.started de mentira
        QVERIFY(api.isEmpty());
    }

    void webhookReceivesHymnChanged()
    {
        registry->activate(HymnalId);
        QVERIFY(!webhooks->add(draft({Hymn})).isEmpty());
        QSignalSpy api(state, &ApiState::eventOccurred);
        const QVariantMap data {{QStringLiteral("hymnal"), QStringLiteral("Harpa Cristã")},
            {QStringLiteral("number"), 15}, {QStringLiteral("stanza"), 2}};
        QVERIFY(hymnal->publish(Hymn, data));

        QTRY_COMPARE_WITH_TIMEOUT(server->requests.size(), 1, NetworkWaitMs);
        const LocalHttpServer::Request request = server->requests.constFirst();
        QCOMPARE(request.headers.value("x-fourclip-event"), QByteArray("hymn.changed"));
        const QJsonObject body = QJsonDocument::fromJson(request.body).object();
        QCOMPARE(body.value(QStringLiteral("event")).toString(), Hymn);
        QCOMPARE(body.value(QStringLiteral("data")).toObject().value(QStringLiteral("number")).toInt(), 15);
        QCOMPARE(api.size(), 1);
        QCOMPARE(api.constFirst().at(0).toString(), Hymn);
    }

    void webhookOfADisabledPluginStaysSavedAndMarked()
    {
        registry->activate(HymnalId);
        const QString id = webhooks->add(draft({QStringLiteral("stream.started"), Hymn}));
        QVERIFY(!id.isEmpty());
        registry->deactivate(HymnalId);

        delete webhooks; // abre de novo, com o plugin desligado
        createWebhooks();
        QCOMPARE(webhooks->webhook(id).value(QStringLiteral("events")).toStringList(),
            (QStringList {QStringLiteral("stream.started"), Hymn}));
        QVERIFY(!webhooks->availableEvents().contains(Hymn));
        QVariantMap edited = webhooks->webhook(id);
        edited.insert(QStringLiteral("name"), QStringLiteral("Painel novo"));
        QVERIFY(webhooks->problem(edited).isEmpty()); // já assinava: continua valendo
        QVERIFY(webhooks->update(id, edited));
        QVERIFY(!webhooks->problem(draft({Hymn})).isEmpty()); // webhook novo não pode assiná-lo
        QVERIFY(webhooks->add(draft({Hymn})).isEmpty());
    }

    void orphanEventAppearsDisabledInChurch()
    {
        registry->deactivate(HymnalId);
        auto owned = std::make_unique<EventPlugin>(QStringLiteral("test.score"),
            QList<plugin::Event> {EventPlugin::event(QStringLiteral("score.changed"), QStringLiteral("nada"))});
        registry->add(std::move(owned));
        registry->activate(QStringLiteral("test.score"));
        QVERIFY(church().value(QStringLiteral("score.changed")).toMap().value(QStringLiteral("available")).toBool());
        const QString id = webhooks->add(draft({QStringLiteral("score.changed")}));
        QVERIFY(!id.isEmpty());
        registry->deactivate(QStringLiteral("test.score"));

        const QVariantMap orphan = church().value(QStringLiteral("score.changed")).toMap();
        QVERIFY(!orphan.value(QStringLiteral("available")).toBool());
        QCOMPARE(orphan.value(QStringLiteral("reason")).toString(), QStringLiteral("Plugin desativado"));
        QCOMPARE(orphan.value(QStringLiteral("label")).toString(), QStringLiteral("Evento de plugin")); // o nome vai embaixo

        QSignalSpy spy(webhooks, &WebhookController::catalogChanged);
        webhooks->remove(id);
        QCOMPARE(spy.size(), 1); // o órfão saiu de Igreja
        QVERIFY(!church().contains(QStringLiteral("score.changed")));
    }

    // NOTIFY só quando o catálogo muda: criar ou apagar um webhook comum não refaz a lista.
    void catalogStaysWhenAWebhookWithoutOrphansComesAndGoes()
    {
        QSignalSpy spy(webhooks, &WebhookController::catalogChanged);
        const QString id = webhooks->add(draft({QStringLiteral("stream.started")}));
        QVERIFY(!id.isEmpty());
        QVariantMap edited = webhooks->webhook(id);
        edited.insert(QStringLiteral("events"), QStringList {QStringLiteral("stream.stopped")});
        QVERIFY(webhooks->update(id, edited));
        webhooks->remove(id);
        QVERIFY(spy.isEmpty());
    }
};

QTEST_GUILESS_MAIN(TestPluginWebhooks)
#include "tst_pluginwebhooks.moc"

#include "EventPlugin.h"
#include "FakeEngine.h"
#include "InputModel.h"
#include "MemorySecretStore.h"
#include "PluginEventRules.h"
#include "PluginRegistry.h"

#include <QDateTime>
#include <QSettings>
#include <QSignalSpy>
#include <QSize>
#include <QTemporaryDir>
#include <QTest>

#include <limits>

using namespace fourclip;
using fourclip::test::EventPlugin;
using fourclip::test::FakeEngine;

namespace {

const QString FirstId = QStringLiteral("test.first");
const QString SecondId = QStringLiteral("test.second");
const QString Score = QStringLiteral("score.changed");
const QString Reserved = QStringLiteral("stream.started"); // nome do 4clip

} // namespace

// Contrato de eventos de plugin: só o que o plugin declarou, só com dados que viram JSON, só
// enquanto ele está ativo, e um nome pertence a um plugin só.
class TestPluginEvents : public QObject
{
    Q_OBJECT

private:
    QTemporaryDir dir;
    std::unique_ptr<QSettings> settings;
    std::unique_ptr<FakeEngine> engine;
    std::unique_ptr<InputModel> inputs;
    MemorySecretStore secrets;
    std::unique_ptr<PluginRegistry> registry;
    EventPlugin *first = nullptr;
    EventPlugin *second = nullptr;

    EventPlugin *add(const QString &id, const QList<plugin::Event> &events)
    {
        auto owned = std::make_unique<EventPlugin>(id, events);
        EventPlugin *plugin = owned.get();
        registry->add(std::move(owned));
        return plugin;
    }

    QStringList declaredNames() const
    {
        QStringList names;
        for (const PluginRegistry::DeclaredEvent &declared : registry->events())
            names.append(declared.event.name);
        return names;
    }

private slots:
    void init()
    {
        settings = std::make_unique<QSettings>(dir.filePath(QStringLiteral("s.ini")), QSettings::IniFormat);
        settings->clear();
        engine = std::make_unique<FakeEngine>();
        inputs = std::make_unique<InputModel>();
        PluginContext::Services services;
        services.inputs = inputs.get();
        services.engine = engine.get();
        services.secrets = &secrets;
        services.storageRoot = dir.filePath(QStringLiteral("plugins"));
        services.isReservedEvent = [](const QString &name) { return name == Reserved; };
        registry = std::make_unique<PluginRegistry>(settings.get(), services);
        first = add(FirstId, {EventPlugin::event(Score), EventPlugin::event(QStringLiteral("Nome Ruim")),
                                 EventPlugin::event(Score), EventPlugin::event(Reserved)});
        second = add(SecondId, {EventPlugin::event(Score), EventPlugin::event(QStringLiteral("other.thing"))});
    }

    void cleanup() { registry.reset(); }

    void namesFollowTheRule()
    {
        QVERIFY(PluginEventRules::isValidName(QStringLiteral("hymn.changed")));
        QVERIFY(PluginEventRules::isValidName(QStringLiteral("bible.verse_shown")));
        QVERIFY(!PluginEventRules::isValidName(QStringLiteral("program"))); // sem ponto: da API
        QVERIFY(!PluginEventRules::isValidName(QStringLiteral("Hymn.Changed")));
        QVERIFY(!PluginEventRules::isValidName(QStringLiteral("hymn.")));
        QVERIFY(!PluginEventRules::isValidName(QString(PluginEventRules::MaxNameLength, QLatin1Char('a')) + QStringLiteral(".b")));
        QVERIFY(PluginEventRules::isValidName(QString(EventName::MaxLength - 2, QLatin1Char('a')) + QStringLiteral(".b")));
    }

    void onlyValidDeclaredEventsOfActivePluginsAreListed()
    {
        QVERIFY(registry->events().isEmpty());
        registry->activate(FirstId);
        QCOMPARE(declaredNames(), QStringList {Score}); // "Nome Ruim", o repetido e o do 4clip saem
        QCOMPARE(registry->events().constFirst().pluginId, FirstId);
    }

    void declaredEventIsPublishedAsJson()
    {
        registry->activate(FirstId);
        QSignalSpy spy(registry.get(), &PluginRegistry::eventPublished);
        const QVariantMap data {{QStringLiteral("number"), 15},
            {QStringLiteral("lines"), QVariantList {QStringLiteral("a"), QVariantMap {{QStringLiteral("b"), true}}}},
            {QStringLiteral("none"), QVariant()}};
        QVERIFY(first->publish(Score, data));
        QCOMPARE(spy.size(), 1);
        QCOMPARE(spy.constFirst().at(0).toString(), Score);
        const QJsonObject json = spy.constFirst().at(1).toJsonObject();
        QCOMPARE(json.value(QStringLiteral("number")).toInt(), 15);
        QVERIFY(json.value(QStringLiteral("lines")).isArray());
    }

    void undeclaredNameIsRefused()
    {
        registry->activate(FirstId);
        QSignalSpy spy(registry.get(), &PluginRegistry::eventPublished);
        QVERIFY(!first->publish(QStringLiteral("other.thing"), {}));
        QVERIFY(!first->publish(QStringLiteral("Nome Ruim"), {}));
        QVERIFY(spy.isEmpty());
    }

    // O host recusa um nome do 4clip declarado pelo plugin: publishEvent devolve false.
    void reservedNameIsRefused()
    {
        registry->activate(FirstId);
        QSignalSpy spy(registry.get(), &PluginRegistry::eventPublished);
        QVERIFY(!first->publish(Reserved, {}));
        QVERIFY(spy.isEmpty());
    }

    void dataThatIsNotJsonIsRefused()
    {
        registry->activate(FirstId);
        QSignalSpy spy(registry.get(), &PluginRegistry::eventPublished);
        QVERIFY(!first->publish(Score, {{QStringLiteral("when"), QDateTime::currentDateTime()}}));
        QVERIFY(!first->publish(Score, {{QStringLiteral("x"), std::numeric_limits<double>::quiet_NaN()}}));
        QVERIFY(!first->publish(Score, {{QStringLiteral("list"), QVariantList {QVariant::fromValue(QSize(1, 2))}}}));
        QVERIFY(spy.isEmpty());
    }

    void inactivePluginNeitherListsNorPublishes()
    {
        registry->activate(FirstId);
        registry->deactivate(FirstId);
        QSignalSpy spy(registry.get(), &PluginRegistry::eventPublished);
        QVERIFY(registry->events().isEmpty());
        QVERIFY(!first->publish(Score, {})); // o host antigo não publica mais
        QVERIFY(spy.isEmpty());
    }

    void aNameBelongsToTheFirstActivePlugin()
    {
        registry->activate(FirstId);
        registry->activate(SecondId);
        QCOMPARE(declaredNames(), (QStringList {Score, QStringLiteral("other.thing")}));
        QVERIFY(!second->publish(Score, {})); // é do primeiro
        QVERIFY(second->publish(QStringLiteral("other.thing"), {}));
        registry->deactivate(FirstId);
        QVERIFY(second->publish(Score, {})); // agora é dele
    }

    void changedAnnouncesActivation()
    {
        QSignalSpy spy(registry.get(), &PluginRegistry::changed);
        registry->activate(FirstId);
        QVERIFY(!spy.isEmpty());
    }
};

QTEST_GUILESS_MAIN(TestPluginEvents)
#include "tst_pluginevents.moc"

#include "ExtFakeHost.h"
#include "HostBridge.h"

#include <QFile>
#include <QSignalSpy>
#include <QtTest>

using take::HostBridge;

class TestHostBridge : public QObject
{
    Q_OBJECT

private:
    static constexpr int OwnInput = 7;
    static constexpr int OtherInput = 8;

    static take::ExternalPluginSpec spec(const QStringList &permissions = {})
    {
        take::ExternalPluginSpec spec;
        spec.manifest.id = QStringLiteral("app.take.teste");
        spec.manifest.permissions = permissions;
        spec.declaredActions = {QStringLiteral("app.take.teste.a")};
        spec.declaredInputTypes = {QStringLiteral("tipo")};
        return spec;
    }

    static void addOwnInput(ExtFakeHost &host)
    {
        host.ownInputs.append({OwnInput, QStringLiteral("Contador"), QStringLiteral("tipo"), {}});
    }

    static QString writeFile(const QString &path)
    {
        QFile file(path);
        if (file.open(QIODevice::WriteOnly))
            file.write("png");
        return path;
    }

    static QVariantMap action(const QString &id)
    {
        return {{QStringLiteral("id"), id}, {QStringLiteral("label"), QStringLiteral("Ação")}};
    }

private slots:
    void callsBeforeHelloAreIgnored()
    {
        ExtFakeHost host;
        HostBridge bridge(spec(), &host);
        bridge.registerAction(action(QStringLiteral("app.take.teste.a")));
        QVERIFY(host.actions.isEmpty());
        QVERIFY(!bridge.publishEvent(QStringLiteral("x"), {}));
    }

    void refusesUnsupportedApi()
    {
        ExtFakeHost host;
        HostBridge bridge(spec(), &host);
        QVERIFY(!bridge.hello(take::plugin::ApiVersion + 1));
        QVERIFY(!bridge.isGreeted());
        QVERIFY(bridge.hello(take::plugin::ApiVersion));
    }

    void undeclaredActionIsRefused()
    {
        ExtFakeHost host;
        HostBridge bridge(spec(), &host);
        bridge.hello(take::plugin::ApiVersion);
        bridge.registerAction(action(QStringLiteral("app.take.teste.outra")));
        bridge.registerAction(action(QStringLiteral("app.take.teste.a")));
        QCOMPARE(host.actions.size(), 1);
        QVERIFY(bridge.hasAction(QStringLiteral("app.take.teste.a")));
        QVERIFY(!bridge.hasAction(QStringLiteral("app.take.teste.outra")));
    }

    void inputTypeKeepsOnlyDeclaredCardActions()
    {
        ExtFakeHost host;
        HostBridge bridge(spec(), &host);
        bridge.hello(take::plugin::ApiVersion);
        bridge.registerInputType(
            {{QStringLiteral("typeId"), QStringLiteral("outro")}, {QStringLiteral("name"), QStringLiteral("X")}});
        QVERIFY(host.types.isEmpty());
        bridge.registerInputType({{QStringLiteral("typeId"), QStringLiteral("tipo")},
                                  {QStringLiteral("name"), QStringLiteral("Tipo")},
                                  {QStringLiteral("cardActions"),
                                   QStringList{QStringLiteral("app.take.teste.a"), QStringLiteral("estranha")}}});
        QCOMPARE(host.types.size(), 1);
        QCOMPARE(host.types.first().cardActions, QStringList{QStringLiteral("app.take.teste.a")});
    }

    void frameOutsideStorageIsRefused()
    {
        ExtFakeHost host;
        addOwnInput(host);
        QTemporaryDir elsewhere;
        HostBridge bridge(spec(), &host);
        bridge.hello(take::plugin::ApiVersion);
        bridge.setInputFrame(OwnInput, writeFile(elsewhere.filePath(QStringLiteral("fora.png"))));
        bridge.setInputFrame(OwnInput, host.storage.filePath(QStringLiteral("../fora.png")));
        bridge.setInputFrame(OwnInput, host.storage.filePath(QStringLiteral("nao-existe.png")));
        QVERIFY(host.frames.isEmpty());
        const QString inside = writeFile(host.storage.filePath(QStringLiteral("quadro.png")));
        bridge.setInputFrame(OwnInput, inside);
        QCOMPARE(host.frames.value(OwnInput), inside);
    }

    void onlyOwnInputsAreTouched()
    {
        ExtFakeHost host;
        addOwnInput(host);
        HostBridge bridge(spec(), &host);
        bridge.hello(take::plugin::ApiVersion);
        bridge.setInputStatus(OtherInput, QStringLiteral("x"));
        bridge.setInputState(OtherInput, {{QStringLiteral("a"), 1}});
        QVERIFY(host.statuses.isEmpty());
        QVERIFY(host.states.isEmpty());
        bridge.setInputStatus(OwnInput, QStringLiteral("ok"));
        QCOMPARE(host.statuses.value(OwnInput), QStringLiteral("ok"));
    }

    void oversizedStateIsRefused()
    {
        ExtFakeHost host;
        addOwnInput(host);
        HostBridge bridge(spec(), &host);
        bridge.hello(take::plugin::ApiVersion);
        bridge.setInputState(OwnInput, {{QStringLiteral("grande"), QString(100 * 1024, QLatin1Char('x'))}});
        QVERIFY(host.states.isEmpty());
    }

    void secretsNeedPermission()
    {
        ExtFakeHost host;
        HostBridge without(spec(), &host);
        without.hello(take::plugin::ApiVersion);
        QVERIFY(!without.writeSecret(QStringLiteral("token"), QStringLiteral("123")));
        QVERIFY(host.secrets.isEmpty());

        HostBridge with(spec({QStringLiteral("secrets")}), &host);
        with.hello(take::plugin::ApiVersion);
        QVERIFY(with.writeSecret(QStringLiteral("token"), QStringLiteral("123")));
        QCOMPARE(with.readSecret(QStringLiteral("token")), QStringLiteral("123"));
    }

    void detachedHostIsNeverCalled()
    {
        ExtFakeHost host;
        HostBridge bridge(spec(), &host);
        bridge.hello(take::plugin::ApiVersion);
        bridge.detachHost();
        bridge.registerAction(action(QStringLiteral("app.take.teste.a")));
        QVERIFY(host.actions.isEmpty());
    }

    void actionRequestRefreshesInputs()
    {
        ExtFakeHost host;
        HostBridge bridge(spec(), &host);
        addOwnInput(host);
        host.onAir = {OwnInput};
        QSignalSpy requested(&bridge, &HostBridge::runActionRequested);
        const int first = bridge.requestAction(QStringLiteral("app.take.teste.a"), OwnInput);
        QCOMPARE(bridge.requestAction(QStringLiteral("app.take.teste.a"), OwnInput), first + 1);
        QCOMPARE(requested.size(), 2);
        QCOMPARE(bridge.inputs().size(), 1);
        QCOMPARE(bridge.inputsOnAir(), QVariantList{OwnInput});
    }
};

QTEST_GUILESS_MAIN(TestHostBridge)
#include "tst_ext_hostbridge.moc"

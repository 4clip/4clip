#include "ExtFakeHost.h"
#include "HostBridge.h"

#include <QDir>
#include <QFile>
#include <QSignalSpy>
#include <QtTest>

#include <memory>

using fourclip::HostBridge;

class TestHostBridge : public QObject
{
    Q_OBJECT

private:
    static constexpr int OwnInput = 7;
    static constexpr int OtherInput = 8;

    static fourclip::ExternalPluginSpec spec(const QStringList &permissions = {})
    {
        fourclip::ExternalPluginSpec spec;
        spec.manifest.id = QStringLiteral("io.fourclip.teste");
        spec.manifest.permissions = permissions;
        spec.declaredActions = {QStringLiteral("io.fourclip.teste.a")};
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

    static constexpr int ReservedPort = 47001;
    static inline const QString LocalServer = QStringLiteral("localServer");

    static QVariantMap page(const QString &url)
    {
        return {{QStringLiteral("url"), url}, {QStringLiteral("width"), 1280}, {QStringLiteral("height"), 720}};
    }

    // Ponte aceita, com um input do plugin e a porta reservada (se houver a permissão).
    static std::unique_ptr<HostBridge> webBridge(ExtFakeHost &host, const QStringList &permissions)
    {
        addOwnInput(host);
        host.showsWeb = true;
        auto bridge = std::make_unique<HostBridge>(spec(permissions), &host);
        bridge->setLocalServerPort(ReservedPort);
        bridge->hello(fourclip::plugin::ApiVersion);
        return bridge;
    }

    // Pasta de pacote com qml/<arquivo> de conteúdo `qml`.
    static void writeQml(const QTemporaryDir &package, const QString &file, const QByteArray &qml)
    {
        QDir(package.path()).mkpath(QStringLiteral("qml"));
        QFile out(QDir(package.path()).filePath(QStringLiteral("qml/%1").arg(file)));
        if (out.open(QIODevice::WriteOnly))
            out.write(qml);
    }

    static fourclip::ExternalPluginSpec packageSpec(const QTemporaryDir &package)
    {
        fourclip::ExternalPluginSpec packaged = spec();
        packaged.workingDirectory = package.path();
        return packaged;
    }

private slots:
    void callsBeforeHelloAreIgnored()
    {
        ExtFakeHost host;
        HostBridge bridge(spec(), &host);
        bridge.registerAction(action(QStringLiteral("io.fourclip.teste.a")));
        QVERIFY(host.actions.isEmpty());
        QVERIFY(!bridge.publishEvent(QStringLiteral("x"), {}));
    }

    void refusesUnsupportedApi()
    {
        ExtFakeHost host;
        HostBridge bridge(spec(), &host);
        QVERIFY(!bridge.hello(1)); // SDK da versão 1: o canal é outro
        QVERIFY(!bridge.hello(fourclip::plugin::ApiVersion + 1));
        QVERIFY(!bridge.isGreeted());
        QVERIFY(bridge.hello(fourclip::plugin::ApiVersion));
    }

    void undeclaredActionIsRefused()
    {
        ExtFakeHost host;
        HostBridge bridge(spec(), &host);
        bridge.hello(fourclip::plugin::ApiVersion);
        bridge.registerAction(action(QStringLiteral("io.fourclip.teste.outra")));
        bridge.registerAction(action(QStringLiteral("io.fourclip.teste.a")));
        QCOMPARE(host.actions.size(), 1);
        QVERIFY(bridge.hasAction(QStringLiteral("io.fourclip.teste.a")));
        QVERIFY(!bridge.hasAction(QStringLiteral("io.fourclip.teste.outra")));
    }

    void inputTypeKeepsOnlyDeclaredCardActions()
    {
        ExtFakeHost host;
        HostBridge bridge(spec(), &host);
        bridge.hello(fourclip::plugin::ApiVersion);
        bridge.registerInputType(
            {{QStringLiteral("typeId"), QStringLiteral("outro")}, {QStringLiteral("name"), QStringLiteral("X")}});
        QVERIFY(host.types.isEmpty());
        bridge.registerInputType({{QStringLiteral("typeId"), QStringLiteral("tipo")},
                                  {QStringLiteral("name"), QStringLiteral("Tipo")},
                                  {QStringLiteral("cardActions"),
                                   QStringList{QStringLiteral("io.fourclip.teste.a"), QStringLiteral("estranha")}}});
        QCOMPARE(host.types.size(), 1);
        QCOMPARE(host.types.first().cardActions, QStringList{QStringLiteral("io.fourclip.teste.a")});
    }

    // A ação de Reiniciar (firstAction) atravessa a ponte só se o pacote a declarou.
    void firstActionMustBeDeclared()
    {
        ExtFakeHost host;
        HostBridge bridge(spec(), &host);
        bridge.hello(fourclip::plugin::ApiVersion);
        bridge.registerInputType({{QStringLiteral("typeId"), QStringLiteral("tipo")},
                                  {QStringLiteral("name"), QStringLiteral("Tipo")},
                                  {QStringLiteral("firstAction"), QStringLiteral("io.fourclip.teste.a")}});
        QCOMPARE(host.types.constLast().firstAction, QStringLiteral("io.fourclip.teste.a"));
        bridge.registerInputType({{QStringLiteral("typeId"), QStringLiteral("tipo")},
                                  {QStringLiteral("name"), QStringLiteral("Tipo")},
                                  {QStringLiteral("firstAction"), QStringLiteral("estranha")}});
        QVERIFY(host.types.constLast().firstAction.isEmpty());
    }

    void frameOutsideStorageIsRefused()
    {
        ExtFakeHost host;
        addOwnInput(host);
        QTemporaryDir elsewhere;
        HostBridge bridge(spec(), &host);
        bridge.hello(fourclip::plugin::ApiVersion);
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
        bridge.hello(fourclip::plugin::ApiVersion);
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
        bridge.hello(fourclip::plugin::ApiVersion);
        bridge.setInputState(OwnInput, {{QStringLiteral("grande"), QString(100 * 1024, QLatin1Char('x'))}});
        QVERIFY(host.states.isEmpty());
    }

    void secretsNeedPermission()
    {
        ExtFakeHost host;
        HostBridge without(spec(), &host);
        without.hello(fourclip::plugin::ApiVersion);
        QVERIFY(!without.writeSecret(QStringLiteral("token"), QStringLiteral("123")));
        QVERIFY(host.secrets.isEmpty());

        HostBridge with(spec({QStringLiteral("secrets")}), &host);
        with.hello(fourclip::plugin::ApiVersion);
        QVERIFY(with.writeSecret(QStringLiteral("token"), QStringLiteral("123")));
        QCOMPARE(with.readSecret(QStringLiteral("token")), QStringLiteral("123"));
    }

    void detachedHostIsNeverCalled()
    {
        ExtFakeHost host;
        HostBridge bridge(spec(), &host);
        bridge.hello(fourclip::plugin::ApiVersion);
        bridge.detachHost();
        bridge.registerAction(action(QStringLiteral("io.fourclip.teste.a")));
        QVERIFY(host.actions.isEmpty());
    }

    void actionRequestRefreshesInputs()
    {
        ExtFakeHost host;
        HostBridge bridge(spec(), &host);
        addOwnInput(host);
        host.onAir = {OwnInput};
        QSignalSpy requested(&bridge, &HostBridge::runActionRequested);
        const int first = bridge.requestAction(QStringLiteral("io.fourclip.teste.a"), OwnInput);
        QCOMPARE(bridge.requestAction(QStringLiteral("io.fourclip.teste.a"), OwnInput), first + 1);
        QCOMPARE(requested.size(), 2);
        QCOMPARE(bridge.inputs().size(), 1);
        QCOMPARE(bridge.inputsOnAir(), QVariantList{OwnInput});
    }

    void webPageNeedsLocalServerAndTheReservedPort_data()
    {
        QTest::addColumn<QString>("url");
        QTest::addColumn<bool>("accepted");
        QTest::newRow("porta reservada") << QStringLiteral("http://127.0.0.1:47001/s3gr3do/") << true;
        QTest::newRow("vazia volta ao quadro") << QString() << true;
        QTest::newRow("outra porta") << QStringLiteral("http://127.0.0.1:47002/") << false;
        QTest::newRow("sem porta") << QStringLiteral("http://127.0.0.1/") << false;
        QTest::newRow("localhost") << QStringLiteral("http://localhost:47001/") << false;
        QTest::newRow("https") << QStringLiteral("https://127.0.0.1:47001/") << false;
        QTest::newRow("internet") << QStringLiteral("http://example.com:47001/") << false;
        QTest::newRow("usuário") << QStringLiteral("http://a:b@127.0.0.1:47001/") << false;
        QTest::newRow("arquivo") << QStringLiteral("file:///etc/hosts") << false;
        QTest::newRow("longa") << QStringLiteral("http://127.0.0.1:47001/%1").arg(QString(3000, QLatin1Char('a')))
                               << false;
    }
    void webPageNeedsLocalServerAndTheReservedPort()
    {
        QFETCH(QString, url);
        QFETCH(bool, accepted);
        ExtFakeHost host;
        const auto bridge = webBridge(host, {LocalServer});
        QCOMPARE(bridge->setInputWebPage(OwnInput, page(url)), accepted);
        QCOMPARE(host.webPages.contains(OwnInput), accepted);
        if (accepted) {
            QCOMPARE(host.webPages.value(OwnInput).url, QUrl(url));
            QCOMPARE(host.webPages.value(OwnInput).size, QSize(1280, 720));
        }
    }

    void webPageWithoutPermissionOrPortIsRefused()
    {
        ExtFakeHost withoutPermission;
        const auto refused = webBridge(withoutPermission, {});
        QVERIFY(!refused->setInputWebPage(OwnInput, page(QStringLiteral("http://127.0.0.1:47001/"))));

        ExtFakeHost withoutPort;
        const auto unreserved = webBridge(withoutPort, {LocalServer});
        unreserved->setLocalServerPort(0);
        QVERIFY(!unreserved->setInputWebPage(OwnInput, page(QStringLiteral("http://127.0.0.1:47001/"))));
        QVERIFY(withoutPermission.webPages.isEmpty());
        QVERIFY(withoutPort.webPages.isEmpty());
    }

    void webPageOnlyOnOwnInputsAndAfterHello()
    {
        ExtFakeHost host;
        addOwnInput(host);
        HostBridge bridge(spec({LocalServer}), &host);
        bridge.setLocalServerPort(ReservedPort);
        QVERIFY(!bridge.setInputWebPage(OwnInput, page(QStringLiteral("http://127.0.0.1:47001/"))));
        bridge.hello(fourclip::plugin::ApiVersion);
        QVERIFY(!bridge.setInputWebPage(OtherInput, page(QStringLiteral("http://127.0.0.1:47001/"))));
        QVERIFY(host.webPages.isEmpty());
    }

    void showsWebPagesFollowsTheHost()
    {
        ExtFakeHost host;
        HostBridge bridge(spec(), &host);
        QVERIFY(!bridge.showsWebPages());
        host.showsWeb = true;
        bridge.refreshFromHost();
        QVERIFY(bridge.showsWebPages());
    }

    void packageQmlComesOnlyFromThePackage()
    {
        QTemporaryDir package;
        writeQml(package, QStringLiteral("Config.qml"), "import QtQuick\nimport FourclipUi\nItem {}\n");
        ExtFakeHost host;
        HostBridge bridge(packageSpec(package), &host);
        bridge.hello(fourclip::plugin::ApiVersion);
        for (const QString &refused : {QStringLiteral("qml/../plugin.json"), QStringLiteral("/etc/Config.qml"),
                                       QStringLiteral("qml/Nao.qml"), QStringLiteral("Config.qml"),
                                       QStringLiteral("qrc:/qml/Main.qml"), QStringLiteral("http://x/qml/Config.qml")}) {
            bridge.registerSettingsPage(refused);
            QVERIFY2(host.settingsPage.isEmpty(), qPrintable(refused));
        }
        bridge.registerSettingsPage(QStringLiteral("qml/Config.qml"));
        QVERIFY(host.settingsPage.isLocalFile());
        QVERIFY(host.settingsPage.toLocalFile().endsWith(QStringLiteral("/qml/Config.qml")));
        bridge.registerWindow(QStringLiteral("qml/Config.qml"));
        QCOMPARE(host.window, host.settingsPage);
    }

    void forbiddenImportBlocksAllPackageQml()
    {
        QTemporaryDir package;
        writeQml(package, QStringLiteral("Config.qml"), "import QtQuick\nItem {}\n");
        writeQml(package, QStringLiteral("Rede.qml"), "import QtQuick\nimport QtNetwork\nItem {}\n");
        ExtFakeHost host;
        HostBridge bridge(packageSpec(package), &host);
        bridge.hello(fourclip::plugin::ApiVersion);
        bridge.registerSettingsPage(QStringLiteral("qml/Config.qml"));
        QVERIFY(host.settingsPage.isEmpty());
    }

    void inputTypeQmlIsResolvedInThePackage()
    {
        QTemporaryDir package;
        writeQml(package, QStringLiteral("Aba.qml"), "import QtQuick\nItem {}\n");
        ExtFakeHost host;
        HostBridge bridge(packageSpec(package), &host);
        bridge.hello(fourclip::plugin::ApiVersion);
        bridge.registerInputType({{QStringLiteral("typeId"), QStringLiteral("tipo")},
                                  {QStringLiteral("name"), QStringLiteral("Tipo")},
                                  {QStringLiteral("tabQml"), QStringLiteral("qml/Aba.qml")},
                                  {QStringLiteral("formQml"), QStringLiteral("http://exemplo.com/Form.qml")}});
        QCOMPARE(host.types.size(), 1);
        QVERIFY(host.types.first().tabQml.toLocalFile().endsWith(QStringLiteral("/qml/Aba.qml")));
        QVERIFY(host.types.first().formQml.isEmpty());
    }

    void controllerOnlyWithTheAgreedName()
    {
        ExtFakeHost host;
        HostBridge bridge(spec(), &host);
        QSignalSpy requested(&bridge, &HostBridge::controllerRequested);
        bridge.registerController(QStringLiteral("controller")); // antes do hello: ignorado
        bridge.hello(fourclip::plugin::ApiVersion);
        bridge.registerController(QStringLiteral("outro"));
        QCOMPARE(requested.size(), 0);
        bridge.registerController(QStringLiteral("controller"));
        QCOMPARE(requested.size(), 1);
        QObject replica;
        bridge.attachController(&replica);
        QCOMPARE(host.controller.data(), &replica);
        bridge.detachHost();
        QObject later;
        bridge.attachController(&later);
        QCOMPARE(host.controller.data(), &replica);
    }
};

QTEST_GUILESS_MAIN(TestHostBridge)
#include "tst_ext_hostbridge.moc"

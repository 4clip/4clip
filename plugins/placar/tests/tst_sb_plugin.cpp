#include "FakeHost.h"

#include "PlacarActions.h"
#include "PlacarPlugin.h"
#include "ScoreboardController.h"
#include "ScoreboardEvents.h"

#include <QFile>
#include <QTest>

using namespace fourclip;
using namespace fourclip::placar;
using fourclip::plugincommon::test::FakeHost;

namespace {

bool isResource(const QUrl &url)
{
    return url.scheme() == QLatin1String("qrc") && QFile::exists(QLatin1Char(':') + url.path());
}

const plugin::Action *findAction(const FakeHost &host, const QString &id)
{
    for (const plugin::Action &action : host.actions) {
        if (action.id == id)
            return &action;
    }
    return nullptr;
}

} // namespace

// Registro do plugin Placar: manifesto, tipo de input com prévia e botões do cartão, ações com
// `remote` (celular e API marcam gol), as da API com parâmetros, o evento declarado; aba e janela
// Placar (abrir só na frente do computador), sem página de configurações; e ações recusadas sem
// input Placar no preset.
class PluginTest : public QObject
{
    Q_OBJECT

private slots:
    void manifestDeclaresIdPermissionsAndEvent()
    {
        const PlacarPlugin plugin;
        const plugin::Manifest manifest = plugin.manifest();
        QCOMPARE(manifest.id, QStringLiteral("io.fourclip.placar"));
        QCOMPARE(manifest.name, QStringLiteral("Placar"));
        QCOMPARE(manifest.apiVersion, plugin::ApiVersion);
        QVERIFY(manifest.permissions.contains(QStringLiteral("localServer")));
        QVERIFY(manifest.permissions.contains(QStringLiteral("storage")));
        QCOMPARE(manifest.events.size(), 1);
        QCOMPARE(manifest.events.constFirst().name, ScoreboardEvents::Changed);
    }

    void registersTheScoreboardType()
    {
        FakeHost host;
        PlacarPlugin plugin;
        plugin.activate(host);
        QCOMPARE(host.types.size(), 1);
        const plugin::InputType &type = host.types.constFirst();
        QCOMPARE(type.typeId, QStringLiteral("scoreboard"));
        QCOMPARE(type.name, QStringLiteral("Placar"));
        QCOMPARE(type.category, QStringLiteral("Plugins"));
        QVERIFY(type.draftPreview);
        QVERIFY2(isResource(type.formQml), qPrintable(type.formQml.toString()));
        QVERIFY2(isResource(type.tabQml), qPrintable(type.tabQml.toString()));
        QCOMPARE(type.cardActions,
                 (QStringList {Actions::HomePlus, Actions::ClockToggle, Actions::AwayPlus, Actions::OpenWindow}));
        QVERIFY(type.nextAction.isEmpty()); // as setas não mexem no placar
        QVERIFY(type.previousAction.isEmpty());
        QVERIFY2(isResource(host.window), qPrintable(host.window.toString()));
        QVERIFY(host.settingsPage.isEmpty()); // sem página em Configurações
        QVERIFY(host.controller != nullptr);
        QVERIFY(QFile::exists(QStringLiteral(":/placar/scoreboard.html")));
        plugin.deactivate();
    }

    void actionsReachThePhoneAndTheApi()
    {
        FakeHost host;
        PlacarPlugin plugin;
        plugin.activate(host);
        for (const QString &id : {Actions::HomePlus, Actions::AwayMinus, Actions::ClockToggle, Actions::NextPeriod,
                                  Actions::AddedPlus, Actions::Undo, Actions::Reset}) {
            const plugin::Action *action = findAction(host, id);
            QVERIFY2(action, qPrintable(id));
            QVERIFY(action->remote);
            QVERIFY(action->parameters.isEmpty());
            QVERIFY(action->label.startsWith(QStringLiteral("Placar › ")));
        }
        QCOMPARE(findAction(host, Actions::HomePlus)->icon, QStringLiteral("plus"));
        QCOMPARE(findAction(host, Actions::ClockToggle)->icon, QStringLiteral("toggle"));
        const plugin::Action *setScore = findAction(host, Actions::SetScore);
        QVERIFY(setScore);
        QVERIFY(setScore->remote);
        QCOMPARE(setScore->parameters, (QStringList {Actions::TeamParam, Actions::ValueParam}));
        for (const QString &id : {Actions::SetClock, Actions::SetPeriod, Actions::SetAdded})
            QCOMPARE(findAction(host, id)->parameters, QStringList {Actions::ValueParam});
        plugin.deactivate();
    }

    void openWindowIsLocalAndOpensTheWindow()
    {
        FakeHost host;
        PlacarPlugin plugin;
        plugin.activate(host);
        const plugin::Action *open = findAction(host, Actions::OpenWindow);
        QVERIFY(open);
        QVERIFY(!open->remote); // nem API nem celular abrem janelas
        QCOMPARE(open->icon, QStringLiteral("open"));
        auto *controller = qobject_cast<ScoreboardController *>(host.controller);
        QVERIFY(controller);
        QVERIFY(!controller->windowOpen());
        QVERIFY(plugin.runAction(Actions::OpenWindow, NoInput)); // mesmo sem placar no preset
        QVERIFY(controller->windowOpen());
        QVERIFY(plugin.runAction(Actions::OpenWindow, NoInput)); // de novo: continua aberta
        QVERIFY(controller->windowOpen());
        plugin.deactivate();
    }

    void actionsNeedAScoreboardInThePreset()
    {
        FakeHost host;
        host.inputType = PlacarPlugin::ScoreboardType;
        PlacarPlugin plugin;
        plugin.activate(host);
        QVERIFY(!plugin.runAction(Actions::HomePlus, NoInput)); // sem placar no preset
        host.addInput(1);
        plugin.inputsChanged();
        QVERIFY(plugin.runAction(Actions::HomePlus, NoInput));
        QVERIFY(plugin.runAction(Actions::AwayPlus, 1));
        QVERIFY(!plugin.runActionWith(Actions::SetScore, NoInput, {})); // sem parâmetros
        QVERIFY(plugin.runActionWith(Actions::SetScore, NoInput,
                                     {{Actions::TeamParam, QStringLiteral("home")}, {Actions::ValueParam, QStringLiteral("3")}}));
        QVERIFY(plugin.runActionWith(Actions::HomePlus, NoInput, {}));
        plugin.deactivate();
        QVERIFY(!plugin.runAction(Actions::HomePlus, NoInput)); // desativado
    }

    void draftPreviewOnlyForItsType()
    {
        FakeHost host;
        PlacarPlugin plugin;
        plugin.activate(host);
        QVERIFY(!plugin.showDraft({1, QStringLiteral("hymnal"), {}}));
        QVERIFY(plugin.showDraft({2, PlacarPlugin::ScoreboardType, {}}));
        QCOMPARE(host.draftFrames.size(), 1);
        plugin.clearDraft();
        plugin.deactivate();
        QVERIFY(!plugin.showDraft({3, PlacarPlugin::ScoreboardType, {}}));
    }

    void retranslateKeepsTheRegistration()
    {
        FakeHost host;
        PlacarPlugin plugin;
        plugin.activate(host);
        plugin.retranslate();
        QVERIFY(!host.types.isEmpty());
        QCOMPARE(host.types.constLast().typeId, PlacarPlugin::ScoreboardType);
        plugin.deactivate();
    }
};

QTEST_MAIN(PluginTest)
#include "tst_sb_plugin.moc"

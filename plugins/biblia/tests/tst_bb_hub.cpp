#include "HubFixture.h"

#include "Actions.h"
#include "BibleEvents.h"
#include "BibliaPlugin.h"

#include <QFileInfo>
#include <QImage>
#include <QTest>

#include <algorithm>

using namespace fourclip;
using namespace fourclip::biblia;
using namespace fourclip::biblia::test;

namespace {

QString firstStatus(int screens)
{
    return QStringLiteral("Salmos 23:1 · 1/%1").arg(screens);
}

QVariantMap styleMap(const QString &model, bool oneVerse = true)
{
    return {{QStringLiteral("model"), model}, {QStringLiteral("oneVerse"), oneVerse}};
}

} // namespace

// A leitura do preset (ReadingHub) e o registro do plugin: ações no input certo, estado gravado
// em todos os inputs Bíblia, reabrir o preset, o que o "Adicionar input" pediu aplicado uma vez,
// a linha do cartão e versão que não está neste computador.
class HubTest : public QObject
{
    Q_OBJECT

private slots:
    void pluginRegistersTypeActionsAndEvent()
    {
        qputenv("FOURCLIP_BIBLIA_URL", "http://127.0.0.1:1"); // a lista de versões falha na hora, sem rede
        plugincommon::test::FakeHost host;
        BibliaPlugin plugin;
        const plugin::Manifest manifest = plugin.manifest();
        QCOMPARE(manifest.id, QStringLiteral("br.com.meuhinario.biblia"));
        QCOMPARE(manifest.name, QStringLiteral("Bíblia"));
        QCOMPARE(manifest.vendor, QStringLiteral("Meu Hinário"));
        QVERIFY(manifest.permissions.contains(QStringLiteral("network:meuhinario.com.br")));
        QVERIFY(manifest.permissions.contains(QStringLiteral("storage")));
        QVERIFY(manifest.permissions.contains(QStringLiteral("localServer")));
        QVERIFY(!manifest.permissions.contains(QStringLiteral("secrets")));
        QCOMPARE(manifest.events.size(), 1);
        QCOMPARE(manifest.events.constFirst().name, BibleEvents::BibleChanged);

        plugin.activate(host);
        QCOMPARE(host.types.size(), 1);
        const plugin::InputType &type = host.types.constFirst();
        QCOMPARE(type.typeId, QStringLiteral("bible"));
        QCOMPARE(type.name, QStringLiteral("Bíblia"));
        QCOMPARE(type.category, QStringLiteral("Plugins"));
        QCOMPARE(type.cardActions,
            QStringList({Actions::Previous, Actions::Toggle, Actions::Next, Actions::OpenWindow}));
        QCOMPARE(type.nextAction, Actions::Next);
        QCOMPARE(type.previousAction, Actions::Previous);
        QVERIFY(type.draftPreview);
        QVERIFY(host.controller);
        QVERIFY(!host.window.isEmpty());
        QVERIFY(!host.settingsPage.isEmpty());

        QCOMPARE(host.actions.size(), 14);
        for (const plugin::Action &action : std::as_const(host.actions)) {
            QCOMPARE(action.remote, action.id != Actions::OpenWindow);
            QVERIFY(action.label.startsWith(QStringLiteral("Bíblia › ")));
        }
        const auto open = std::find_if(host.actions.cbegin(), host.actions.cend(),
            [](const plugin::Action &action) { return action.id == Actions::Open; });
        QVERIFY(open != host.actions.cend());
        QCOMPARE(open->parameters, QStringList({Actions::ReferenceParam, Actions::VersionParam}));
        plugin.deactivate();
    }

    void actionsActOnTheRightInputAndSkipOthers()
    {
        HubFixture f;
        QVERIFY(f.loadMini());
        f.addInputs(2);
        f.hub->setInputStyle(2, styleMap(QStringLiteral("full"), false));
        QVERIFY(f.hub->presentPassage(psalm23()));

        QVERIFY(f.hub->runAction(Actions::Next, 1)); // input 1: um versículo por tela
        QCOMPARE(f.hub->reading().verse(), 2);
        QCOMPARE(f.hub->inputView(1).value(QStringLiteral("screen")).toInt(), 2);
        // O input 2 junta versículos: o versículo 2 cai na primeira tela dele.
        QCOMPARE(f.hub->inputView(2).value(QStringLiteral("screen")).toInt(), 1);

        QVERIFY(!f.hub->runAction(Actions::Next, 99)); // não é um input Bíblia
        QCOMPARE(f.hub->reading().verse(), 2);
        QVERIFY(f.hub->inputView(99).isEmpty());
    }

    void endOfPassageStopsAndHiddenFirstArrowShows()
    {
        HubFixture f;
        QVERIFY(f.loadMini());
        f.addInputs(1);
        QVERIFY(f.hub->presentPassage(psalm23(5, 6)));
        QVERIFY(f.hub->runAction(Actions::Next, 1));
        QVERIFY(!f.hub->runAction(Actions::Next, 1)); // fim da passagem
        QVERIFY(f.hub->runAction(Actions::Stop, 1));
        QVERIFY(!f.hub->reading().visible());
        QVERIFY(f.hub->runAction(Actions::First, 1));
        QVERIFY(f.hub->runAction(Actions::Next, NoInput)); // oculta: só mostra
        QVERIFY(f.hub->reading().visible());
        QCOMPARE(f.hub->reading().verse(), 5);
    }

    void cardLineFollowsTheReading()
    {
        HubFixture f;
        QVERIFY(f.loadMini());
        f.addInputs(1);
        QCOMPARE(f.host.statuses.value(1), QStringLiteral("Nenhuma passagem"));
        QVERIFY(f.hub->presentPassage(psalm23()));
        QCOMPARE(f.host.statuses.value(1), firstStatus(int(screensOf(psalm23()).size())));
        QVERIFY(f.hub->runAction(Actions::Toggle, 1));
        QCOMPARE(f.host.statuses.value(1), QStringLiteral("Salmos 23:1 · oculto"));
        QVERIFY(QFileInfo::exists(f.host.frames.value(1)));
        QCOMPARE(QImage(f.host.frames.value(1)).size(), QSize(1920, 1080));
    }

    void stateIsSavedInEveryInputAndPresetReopens()
    {
        HubFixture f;
        QVERIFY(f.loadMini());
        f.addInputs(2);
        QVERIFY(f.hub->presentPassage(psalm23()));
        QVERIFY(f.hub->enqueuePassage(john3()));
        QVERIFY(f.hub->runAction(Actions::Next, 1));
        for (const plugin::InputRef &ref : std::as_const(f.host.refs)) {
            QCOMPARE(ref.state.value(QStringLiteral("v")).toInt(), 1);
            QCOMPARE(Passage::fromMap(ref.state.value(QStringLiteral("reading")).toMap()
                                          .value(QStringLiteral("passage")).toMap()),
                psalm23());
        }

        const BibleReading before = f.hub->reading();
        ReadingHub reopened(&f.host, f.versions.get(), f.store.get(), f.host.storagePath() + QStringLiteral("/f2"));
        reopened.syncInputs();
        QVERIFY(reopened.reading() == before);
        QCOMPARE(reopened.queue()->count(), 2);
    }

    void draftAddsAreAppliedOnce()
    {
        HubFixture f;
        QVERIFY(f.loadMini());
        QVariantMap first = psalm23().toMap();
        first.insert(QStringLiteral("verse"), 3);
        f.host.addInput(1, {{QStringLiteral("firstPassage"), first},
                            {QStringLiteral("queueAdd"), QVariantList{john3().toMap(), psalm23().toMap()}}});
        f.hub->syncInputs();
        QCOMPARE(f.hub->reading().passage(), psalm23());
        QCOMPARE(f.hub->reading().verse(), 3);
        QVERIFY(f.hub->reading().visible());
        QCOMPARE(f.hub->reading().queue().size(), 2); // a passagem aberta já estava no queueAdd
        const QVariantMap saved = f.host.refs.constFirst().state;
        QVERIFY(!saved.contains(QStringLiteral("firstPassage")));
        QVERIFY(!saved.contains(QStringLiteral("queueAdd")));

        QVERIFY(f.hub->runAction(Actions::Next, 1));
        f.hub->syncInputs(); // de novo: nada é reaplicado
        QCOMPARE(f.hub->reading().verse(), 4);
        QCOMPARE(f.hub->reading().queue().size(), 2);
    }

    void versionNotOnThisComputer()
    {
        HubFixture f;
        QVERIFY(f.loadMini());
        BibleReading reading;
        QVERIFY(reading.open({QStringLiteral("outra"), QStringLiteral("PSA"), 23, 1, 2}, true));
        f.host.addInput(1, {{QStringLiteral("reading"), reading.toMap()}});
        f.hub->syncInputs();
        QCOMPARE(f.host.statuses.value(1), QStringLiteral("Versão outra não baixada"));
        QVERIFY(!f.hub->presentPassage({QStringLiteral("outra"), QStringLiteral("PSA"), 23, 1, 2}));
        QVERIFY(!f.hub->runAction(Actions::Next, 1));
        QVERIFY(f.hub->presentPassage(psalm23())); // a baixada continua valendo
    }

    void installedVersionLoadsThenDraws()
    {
        HubFixture f;
        QVERIFY(f.installMini());
        f.addInputs(1);
        QSignalSpy loaded(f.versions.get(), &LoadedVersions::loaded);
        QVERIFY(f.hub->presentPassage(psalm23())); // baixada, ainda não em memória
        QCOMPARE(f.host.statuses.value(1), QStringLiteral("Carregando a Bíblia…"));
        QVERIFY(loaded.wait());
        QCOMPARE(f.host.statuses.value(1), firstStatus(int(screensOf(psalm23()).size())));
    }

    void windowActionTogglesWithoutInputs()
    {
        HubFixture f;
        QVERIFY(!f.hub->windowOpen());
        QVERIFY(f.hub->runAction(Actions::OpenWindow, NoInput));
        QVERIFY(f.hub->windowOpen());
        QVERIFY(!f.hub->runAction(Actions::Next, NoInput)); // nenhum input Bíblia
        QVERIFY(!f.hub->presentPassage(psalm23()));
    }
};

QTEST_MAIN(HubTest)
#include "tst_bb_hub.moc"

#include "HubFixture.h"

#include "OnAirWatch.h"
#include "PlacarActions.h"
#include "ScoreboardController.h"
#include "ScoreboardState.h"

#include <QTest>

using namespace airo;
using namespace airo::placar;
using namespace airo::placar::test;

// O jogo do preset: o formulário cria o jogo no primeiro input, ele é repetido em todos os inputs
// Placar, o de maior revisão vence ao abrir, e cada mudança chega ao cartão e ao state da API.
class HubTest : public QObject
{
    Q_OBJECT

private slots:
    void newInputWithSetupCreatesTheGame()
    {
        HubFixture f;
        f.addInput(1, draftState(QStringLiteral("basketball")));
        QVERIFY(f.hub->hasMatch());
        QCOMPARE(f.hub->match().setup().sport, Sport::Basketball);
        QCOMPARE(f.hub->match().team(Side::Home).shortName, QStringLiteral("SED"));
        const QVariantMap state = f.stateOf(1);
        QCOMPARE(state.value(QStringLiteral("version")).toInt(), 1);
        QCOMPARE(state.value(QStringLiteral("match")).toString(), QStringLiteral("main"));
        QCOMPARE(state.value(QStringLiteral("layout")).toString(), QStringLiteral("bar"));
        QVERIFY(!state.contains(QStringLiteral("setup"))); // o rascunho sai no primeiro commit
        QVERIFY(!state.contains(QStringLiteral("home")));
        QVERIFY(!f.gameOf(1).value(QStringLiteral("uid")).toString().isEmpty());
        QCOMPARE(f.gameOf(1).value(QStringLiteral("revision")).toLongLong(), qlonglong(1));
    }

    void inputWithoutStateGetsTheDefaultGame()
    {
        HubFixture f;
        f.addInput(1); // modelo "Evento esportivo": estado vazio
        QVERIFY(f.hub->hasMatch());
        QCOMPARE(f.hub->match().setup().sport, Sport::Football);
        QCOMPARE(f.hub->match().team(Side::Home).name, QStringLiteral("Casa"));
        QCOMPARE(f.hub->match().team(Side::Home).shortName, QStringLiteral("CAS"));
        QCOMPARE(f.hub->match().team(Side::Away).name, QStringLiteral("Visitante"));
        QCOMPARE(f.hub->match().team(Side::Away).shortName, QStringLiteral("VIS"));
    }

    void secondInputGetsTheSameGame()
    {
        HubFixture f;
        f.addInput(1, draftState());
        QVERIFY(f.run(Actions::HomePlus));
        f.addInput(2, draftState(QStringLiteral("volleyball"))); // com jogo, só o visual vale
        QCOMPARE(f.hub->match().setup().sport, Sport::Football);
        QCOMPARE(f.points(Side::Home), 1);
        QCOMPARE(f.gameOf(2), f.gameOf(1));
        QVERIFY(!f.stateOf(2).contains(QStringLiteral("setup")));
    }

    void stateIsRepeatedInEveryInputOnEachChange()
    {
        HubFixture f;
        f.addInput(1, draftState());
        f.addInput(2);
        QVERIFY(f.run(Actions::AwayPlus));
        QCOMPARE(f.gameOf(1), f.gameOf(2));
        QCOMPARE(f.gameOf(1).value(QStringLiteral("away")).toMap().value(QStringLiteral("points")).toInt(), 1);
        QCOMPARE(f.gameOf(1).value(QStringLiteral("revision")).toLongLong(), qlonglong(2));
    }

    void newestRevisionWinsWhenThePresetOpens()
    {
        HubFixture f;
        f.host.addInput(1, {{QStringLiteral("game"), savedGame(1, 3)}});
        f.host.addInput(2, {{QStringLiteral("game"), savedGame(4, 5)}});
        f.hub->syncInputs();
        QCOMPARE(f.points(Side::Home), 4);
        QCOMPARE(f.hub->match().revision(), qint64(5)); // abrir não é mudança
        QCOMPARE(f.gameOf(1), f.gameOf(2));
    }

    void openingAPresetBringsTheClockBackPaused()
    {
        HubFixture f;
        f.addInput(1, {{QStringLiteral("game"), savedGame(0, 7, true)}});
        QVERIFY(!f.hub->match().clock().running());
        QCOMPARE(f.hub->match().clockDisplayMs(f.now), qint64(60 * 1000));
    }

    void removingOneInputKeepsTheGame()
    {
        HubFixture f;
        f.addInput(1, draftState());
        f.addInput(2);
        QVERIFY(f.run(Actions::HomePlus));
        const QString uid = f.hub->match().uid();
        f.removeInput(1);
        QVERIFY(f.hub->hasMatch());
        QCOMPARE(f.hub->match().uid(), uid);
        QCOMPARE(f.points(Side::Home), 1);
    }

    void runningClockSurvivesAnInputAdded()
    {
        HubFixture f;
        f.addInput(1, draftState());
        QVERIFY(f.run(Actions::ClockToggle));
        f.now += 5000;
        f.addInput(2);
        QVERIFY(f.hub->match().clock().running());
        QCOMPARE(f.hub->match().clockDisplayMs(f.now), qint64(5000));
    }

    void withoutInputsTheApiStateLeaves()
    {
        HubFixture f;
        f.addInput(1, draftState());
        QVERIFY(f.host.states.contains(ScoreboardState::Key));
        f.removeInput(1);
        QVERIFY(!f.hub->hasMatch());
        QVERIFY(!f.host.states.contains(ScoreboardState::Key));
        QVERIFY(!f.run(Actions::HomePlus)); // sem placar no preset
    }

    void apiStateDescribesTheGame()
    {
        HubFixture f;
        f.addInput(4, draftState());
        QVERIFY(f.run(Actions::HomePlus));
        const QVariantMap state = f.host.states.value(ScoreboardState::Key);
        QCOMPARE(state.value(QStringLiteral("input")).toInt(), 4);
        QCOMPARE(state.value(QStringLiteral("match")).toString(), QStringLiteral("main"));
        QCOMPARE(state.value(QStringLiteral("sport")).toString(), QStringLiteral("football"));
        const QVariantMap period = state.value(QStringLiteral("period")).toMap();
        QCOMPARE(period.value(QStringLiteral("index")).toInt(), 0);
        QCOMPARE(period.value(QStringLiteral("kind")).toString(), QStringLiteral("regular"));
        QCOMPARE(period.value(QStringLiteral("label")).toString(), QStringLiteral("1º tempo"));
        QCOMPARE(period.value(QStringLiteral("short")).toString(), QStringLiteral("1T"));
        const QVariantMap clock = state.value(QStringLiteral("clock")).toMap();
        QCOMPARE(clock.value(QStringLiteral("at")).toLongLong(), qlonglong(SampleWallMs));
        QCOMPARE(clock.value(QStringLiteral("direction")).toString(), QStringLiteral("up"));
        const QVariantMap home = state.value(QStringLiteral("home")).toMap();
        QCOMPARE(home.value(QStringLiteral("short")).toString(), QStringLiteral("SED"));
        QCOMPARE(home.value(QStringLiteral("color")).toString(), QStringLiteral("#D92D20"));
        QCOMPARE(home.value(QStringLiteral("points")).toInt(), 1);
        QCOMPARE(state.value(QStringLiteral("revision")).toLongLong(), qlonglong(2));
    }

    void cardStatusSaysScorePeriodAndStoppedClock()
    {
        HubFixture f;
        f.addInput(1, draftState());
        QVERIFY(f.run(Actions::HomePlus));
        QVERIFY(f.run(Actions::HomePlus));
        QVERIFY(f.run(Actions::AwayPlus));
        QCOMPARE(f.host.statuses.value(1), QStringLiteral("SED 2 × 1 VNV · 1º tempo · relógio parado"));
        QVERIFY(f.run(Actions::ClockToggle));
        QCOMPARE(f.host.statuses.value(1), QStringLiteral("SED 2 × 1 VNV · 1º tempo"));
        QVERIFY(f.run(Actions::NextPeriod)); // intervalo: sem relógio, nada de "parado"
        QCOMPARE(f.host.statuses.value(1), QStringLiteral("SED 2 × 1 VNV · Intervalo"));
    }

    void volleyStatusShowsSetsAndSetPoints()
    {
        HubFixture f;
        f.addInput(1, draftState(QStringLiteral("volleyball")));
        QVERIFY(f.run(Actions::AwayPlus));
        QVERIFY(f.run(Actions::NextPeriod)); // o set vai para o visitante
        QVERIFY(f.run(Actions::HomePlus));
        QCOMPARE(f.host.statuses.value(1), QStringLiteral("SED 0 (1) × (0) 1 VNV · 2º set"));
    }

    void statusDoesNotChangeEverySecond()
    {
        HubFixture f;
        f.addInput(1, draftState());
        QVERIFY(f.run(Actions::ClockToggle));
        const QString status = f.host.statuses.value(1);
        f.now += 3000;
        f.hub->tick();
        QCOMPARE(f.host.statuses.value(1), status);
    }

    void eachInputHasItsOwnLook()
    {
        HubFixture f;
        f.addInput(1, draftState());
        f.addInput(2);
        f.hub->setLook(2, ScoreboardLook {ScoreboardLook::Layout::FullScreen, ScoreboardLook::Corner::TopRight});
        QCOMPARE(f.stateOf(2).value(QStringLiteral("layout")).toString(), QStringLiteral("full"));
        QCOMPARE(f.stateOf(2).value(QStringLiteral("corner")).toString(), QStringLiteral("topRight"));
        QCOMPARE(f.stateOf(1).value(QStringLiteral("layout")).toString(), QStringLiteral("bar"));
        QCOMPARE(f.gameOf(2), f.gameOf(1)); // o visual não muda o jogo
        f.hub->setLook(99, {}); // não é Placar: ignorado
    }

    void actionOnAnotherInputIsRefused()
    {
        HubFixture f;
        f.addInput(1, draftState());
        QVERIFY(!f.hub->runAction(Actions::HomePlus, 42));
        QVERIFY(f.hub->runAction(Actions::HomePlus, 1));
        QCOMPARE(f.hub->targetOf(NoInput), 1);
    }

    void targetIsTheInputOnAir()
    {
        HubFixture f;
        f.addInput(1, draftState());
        f.addInput(2);
        f.host.onAir = {2};
        QCOMPARE(f.hub->targetOf(NoInput), 2);
    }

    // O `controller` do QML (aba e janela Placar): só repassa ao hub, validando o que vem da tela.

    void controllerIgnoresUnknownSidesAndChoices()
    {
        HubFixture f;
        ScoreboardController controller(f.hub.get(), nullptr);
        f.addInput(1, draftState());
        QVERIFY(!controller.addPoints(QStringLiteral("left"), 1));
        QVERIFY(controller.addPoints(QStringLiteral("away"), 1));
        QCOMPARE(f.points(Side::Away), 1);
        QVERIFY(!controller.resolveResume(QStringLiteral("primary"))); // sem aviso
        QVERIFY(!controller.resolveResume(QStringLiteral("maybe")));
        QVERIFY(!controller.setClockText(QStringLiteral("abc")));
        QVERIFY(controller.setClockText(QStringLiteral("32:10")));
        QCOMPARE(controller.clockText(), QStringLiteral("32:10"));
        QVERIFY(controller.inputLook(99).isEmpty()); // não é Placar
    }

    // O que a tela liga e desliga vem do jogo, não de comparações no QML.
    void controllerTellsWhatCanBeDoneNow()
    {
        HubFixture f;
        ScoreboardController controller(f.hub.get(), nullptr);
        f.addInput(1, draftState());
        QVERIFY(controller.canChangePoints());
        QVERIFY(controller.canGoNext());
        QVERIFY(!controller.canGoBack());
        QVERIFY(!controller.home().value(QStringLiteral("canRemove")).toBool());
        QVERIFY(controller.addPoints(QStringLiteral("home"), 1));
        QVERIFY(controller.home().value(QStringLiteral("canRemove")).toBool());
        QVERIFY(controller.goToPeriod(6)); // futebol: Fim de jogo
        QVERIFY(!controller.canChangePoints());
        QVERIFY(!controller.canGoNext());
        QVERIFY(!controller.home().value(QStringLiteral("canRemove")).toBool());
        const QVariantMap limits = controller.setupLimits();
        QCOMPARE(limits.value(QStringLiteral("maxMinutes")).toInt(), GameSetup::MaxPeriodMinutes);
        QCOMPARE(limits.value(QStringLiteral("bestOfOptions")).toList(), (QVariantList {3, 5}));
        QVERIFY(controller.setupFields(QStringLiteral("volleyball")).value(QStringLiteral("bestOf")).toBool());
        QVERIFY(!controller.setupFields(QStringLiteral("football")).value(QStringLiteral("bestOf")).toBool());
    }

    // Antes escolher de novo o mesmo esporte (ou a mesma contagem) zerava o jogo.
    void theSameSetupIsNotAChange()
    {
        HubFixture f;
        ScoreboardController controller(f.hub.get(), nullptr);
        f.addInput(1, draftState());
        QVERIFY(controller.addPoints(QStringLiteral("home"), 1));
        const qint64 revision = f.hub->match().revision();
        QVERIFY(!controller.changesSetup(controller.setup()));
        QVERIFY(!controller.setSetup(controller.setup()));
        QCOMPARE(f.points(Side::Home), 1);
        QCOMPARE(f.hub->match().revision(), revision);
        QVariantMap shorter = controller.setup();
        shorter.insert(QStringLiteral("periodMinutes"), 40);
        QVERIFY(controller.changesSetup(shorter));
    }

    void looksAndDraftInfoNotifyWhenTheyChange()
    {
        HubFixture f;
        ScoreboardController controller(f.hub.get(), nullptr);
        QVERIFY(!controller.draftInfo().value(QStringLiteral("hasMatch")).toBool());
        f.addInput(1, draftState());
        QVERIFY(controller.draftInfo().value(QStringLiteral("hasMatch")).toBool());
        QSignalSpy looks(&controller, &ScoreboardController::looksChanged);
        controller.setInputLook(1, QStringLiteral("full"), QStringLiteral("topLeft"));
        QCOMPARE(looks.count(), 1);
        QCOMPARE(controller.looks().value(QStringLiteral("1")).toMap().value(QStringLiteral("layout")).toString(),
                 QStringLiteral("full"));
        controller.setInputLook(1, QStringLiteral("full"), QStringLiteral("topLeft")); // igual
        QCOMPARE(looks.count(), 1);
    }

    void controllerTellsWhatPlusAndMinusChange()
    {
        HubFixture f;
        ScoreboardController controller(f.hub.get(), nullptr);
        f.addInput(1, draftState());
        QVERIFY(controller.addPoints(QStringLiteral("home"), 2));
        QCOMPARE(controller.home().value(QStringLiteral("inPlay")).toInt(), 2);
        QCOMPARE(controller.periodKind(), QStringLiteral("regular"));
        QVERIFY(controller.goToPeriod(5)); // futebol: pênaltis
        QCOMPARE(controller.periodKind(), QStringLiteral("shootout"));
        QVERIFY(controller.showsShootout());
        QCOMPARE(controller.home().value(QStringLiteral("points")).toInt(), 2);
        QCOMPARE(controller.home().value(QStringLiteral("inPlay")).toInt(), 0); // +1 vai aos pênaltis
        QVERIFY(!controller.usesSets());
    }

    void controllerSaysWhenTheMatchStarted()
    {
        HubFixture f;
        ScoreboardController controller(f.hub.get(), nullptr);
        QVERIFY(!controller.matchStarted()); // sem jogo
        f.addInput(1, draftState());
        QVERIFY(!controller.matchStarted());
        QVERIFY(controller.toggleClock());
        f.now += 1000;
        QVERIFY(controller.matchStarted()); // o relógio andou
        QVERIFY(controller.reset());
        QVERIFY(!controller.matchStarted());
        QVERIFY(controller.setSetup(SportRules::defaultsFor(Sport::Basketball).toMap()));
        QCOMPARE(controller.sport(), QStringLiteral("basketball"));
        QCOMPARE(controller.pointButtons(), (QVariantList {1, 2, 3}));
    }

    void controllerForwardsTheResumeNotice()
    {
        HubFixture f;
        ScoreboardController controller(f.hub.get(), nullptr);
        QSignalSpy noticed(&controller, &ScoreboardController::resumeNoticeChanged);
        f.wall = SampleWallMs + 60 * 1000;
        f.addInput(1, {{QStringLiteral("game"), savedGame(0, 4, true)}});
        QCOMPARE(noticed.count(), 1);
        QCOMPARE(controller.resumeNotice().value(QStringLiteral("kind")).toString(), QStringLiteral("running"));
        QVERIFY(controller.resolveResume(QStringLiteral("secondary")));
        QVERIFY(controller.resumeNotice().isEmpty());
        QCOMPARE(controller.clockText(), QStringLiteral("2:00")); // 1:00 + 1 min parado
        QVERIFY(!controller.clockRunning());
    }

    void windowOpenNotifiesOnlyOnChange()
    {
        HubFixture f;
        ScoreboardController controller(f.hub.get(), nullptr);
        QSignalSpy opened(&controller, &ScoreboardController::windowOpenChanged);
        controller.setWindowOpen(true);
        controller.setWindowOpen(true);
        QCOMPARE(opened.count(), 1);
        controller.setWindowOpen(false);
        QCOMPARE(opened.count(), 2);
        QCOMPARE(controller.onAirText(), QStringLiteral("Fora do ar")); // sem OnAirWatch
    }

    void onAirTextListsScoreboardsOnAir()
    {
        HubFixture f;
        OnAirWatch onAir(&f.host, [&f](InputId input) { return f.hub->contains(input); });
        ScoreboardController controller(f.hub.get(), &onAir);
        f.addInput(1, draftState());
        f.addInput(2);
        QSignalSpy changed(&controller, &ScoreboardController::onAirChanged);
        controller.setWindowOpen(true);
        QCOMPARE(controller.onAirText(), QStringLiteral("Fora do ar"));
        QCOMPARE(changed.count(), 0);
        f.host.live = {2, 7}; // 7: de outro tipo, fora da conta
        onAir.check();
        QCOMPARE(controller.onAirText(), QStringLiteral("No ar: Hinário 2"));
        QVERIFY(controller.onAir());
        QCOMPARE(changed.count(), 1);
        onAir.check(); // nada mudou
        QCOMPARE(changed.count(), 1);
        f.host.live = {2, 1};
        onAir.check();
        QCOMPARE(controller.onAirText(), QStringLiteral("No ar: Hinário 2, Hinário 1"));
    }

    // Antes o preview contava, e a janela dizia "No ar" em vermelho com o placar fora da transmissão.
    void onlyInThePreviewIsOffAir()
    {
        HubFixture f;
        OnAirWatch onAir(&f.host, [&f](InputId input) { return f.hub->contains(input); });
        ScoreboardController controller(f.hub.get(), &onAir);
        f.addInput(1, draftState());
        f.host.onAir = {1}; // inputsOnAir inclui o preview
        f.host.live = {};   // program e overlays: nada do Placar
        controller.setWindowOpen(true);
        QCOMPARE(controller.onAirText(), QStringLiteral("Fora do ar"));
        QVERIFY(!controller.onAir());
    }
};

QTEST_MAIN(HubTest)
#include "tst_sb_hub.moc"

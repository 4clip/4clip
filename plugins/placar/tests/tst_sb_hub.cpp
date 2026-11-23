#include "HubFixture.h"

#include "PlacarActions.h"
#include "ScoreboardState.h"

#include <QTest>

using namespace take;
using namespace take::placar;
using namespace take::placar::test;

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
};

QTEST_MAIN(HubTest)
#include "tst_sb_hub.moc"

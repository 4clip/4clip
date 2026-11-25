#include "DemoProject.h"
#include "FakeEngine.h"
#include "InputModel.h"
#include "SwitcherController.h"

#include <QSignalSpy>
#include <QTemporaryFile>
#include <QTest>

using namespace fourclip;
using fourclip::test::FakeEngine;

class TestSwitcherController : public QObject
{
    Q_OBJECT

private:
    FakeEngine *engine = nullptr;
    InputModel *inputs = nullptr;
    TransitionsController *transitions = nullptr;
    SwitcherController *switcher = nullptr;

    static constexpr int StingerButton = 3; // o 4º botão padrão

private slots:
    void init()
    {
        engine = new FakeEngine(this);
        inputs = new InputModel(this);
        inputs->setInputs(makeDemoProject().inputs);
        transitions = new TransitionsController(this);
        switcher = new SwitcherController(engine, inputs, transitions, this);
        switcher->reset(1, 4); // program: Câmera Púlpito, preview: Boas-vindas
    }

    void cleanup()
    {
        delete switcher;
        delete transitions;
        delete inputs;
        delete engine;
    }

    void resetSetsSourcesAndIgnoresUnknownInputs()
    {
        QCOMPARE(switcher->programId(), 1);
        QCOMPARE(switcher->previewId(), 4);
        QCOMPARE(engine->programSource, 1);
        QCOMPARE(engine->previewSource, 4);

        switcher->reset(999, 2);
        QCOMPARE(switcher->programId(), NoInput);
        QCOMPARE(switcher->previewId(), 2);
    }

    void selectPreviewChangesPreviewOnly()
    {
        QSignalSpy previewSpy(switcher, &SwitcherController::previewIdChanged);
        QSignalSpy programSpy(switcher, &SwitcherController::programIdChanged);

        switcher->selectPreview(2);

        QCOMPARE(switcher->previewId(), 2);
        QCOMPARE(engine->previewSource, 2);
        QCOMPARE(previewSpy.count(), 1);
        QCOMPARE(programSpy.count(), 0);
    }

    void selectPreviewIgnoresUnknownInput()
    {
        switcher->selectPreview(999);
        QCOMPARE(switcher->previewId(), 4);
    }

    void cutSwapsProgramAndPreview()
    {
        switcher->cut();

        QCOMPARE(switcher->programId(), 4);
        QCOMPARE(switcher->previewId(), 1);
        QCOMPARE(switcher->lastTransition(), QStringLiteral("Cut"));
        QVERIFY(!switcher->transitioning());
        QCOMPARE(engine->programSource, 4);
    }

    void autoTransitionRunsUntilEngineFinishes()
    {
        QSignalSpy positionSpy(switcher, &SwitcherController::transitionPositionChanged);

        switcher->runTransition(QStringLiteral("Wipe"));

        QVERIFY(switcher->transitioning());
        QCOMPARE(switcher->incomingId(), 4);
        QCOMPARE(engine->startedTransitions.size(), 1);
        QCOMPARE(engine->startedTransitions.constFirst().kind, TransitionKind::Wipe);
        QCOMPARE(engine->startedTransitions.constFirst().durationMs, 800);
        QCOMPARE(switcher->programId(), 1); // ainda não trocou

        engine->progress(0.5);
        QCOMPARE(switcher->transitionPosition(), 0.5);
        QVERIFY(positionSpy.count() > 0);

        engine->finish();
        QVERIFY(!switcher->transitioning());
        QCOMPARE(switcher->programId(), 4);
        QCOMPARE(switcher->previewId(), 1);
        QCOMPARE(switcher->incomingId(), NoInput);
        QCOMPARE(switcher->transitionPosition(), 0.0);
    }

    void commandsAreIgnoredDuringTransition()
    {
        switcher->runTransition(QStringLiteral("Fade"));
        QVERIFY(switcher->transitioning());

        switcher->cut();
        switcher->quickPlay();
        switcher->selectPreview(2);
        switcher->cutDirect(3);

        QCOMPARE(engine->startedTransitions.size(), 1);
        QCOMPARE(switcher->previewId(), 4);
        QCOMPARE(switcher->programId(), 1);
    }

    void quickPlayUsesDefaultTransition()
    {
        switcher->quickPlay();
        QCOMPARE(engine->startedTransitions.constFirst().kind, TransitionKind::Fade);
        QCOMPARE(switcher->lastTransition(), QStringLiteral("Fade"));
    }

    void unknownTransitionDoesNothing()
    {
        switcher->runTransition(QStringLiteral("Inexistente"));
        QVERIFY(!switcher->transitioning());
        QVERIFY(engine->startedTransitions.isEmpty());
    }

    void cutDirectChangesProgramButKeepsPreview()
    {
        switcher->cutDirect(3);

        QCOMPARE(switcher->programId(), 3);
        QCOMPARE(switcher->previewId(), 4);
        QCOMPARE(engine->programSource, 3);
        QCOMPARE(switcher->lastTransition(), QStringLiteral("Cut"));
    }

    void tBarIsDrivenByOperatorNotEngine()
    {
        switcher->setTBar(0.3);
        QVERIFY(switcher->transitioning());
        QCOMPARE(switcher->transitionPosition(), 0.3);
        QCOMPARE(engine->manualPositions.constLast(), 0.3);
        QVERIFY(engine->startedTransitions.isEmpty()); // manual não dispara animação

        // Um "finished" do motor não encerra a transição manual.
        engine->finish();
        QVERIFY(switcher->transitioning());

        switcher->setTBar(1.0);
        QVERIFY(!switcher->transitioning());
        QCOMPARE(switcher->programId(), 4);
        QCOMPARE(switcher->previewId(), 1);
    }

    void tBarAtZeroDoesNotStartTransition()
    {
        switcher->setTBar(0.0);
        QVERIFY(!switcher->transitioning());
    }

    void tBarAfterCutUsesDefaultTransition()
    {
        switcher->cut();
        switcher->setTBar(0.5);
        QCOMPARE(switcher->lastTransition(), QStringLiteral("Fade"));
    }

    // --- T-bar com o mouse (moveTBar/releaseTBar) ---------------------------------------

    // Bug: soltar em 97% deixava a transição parada e os botões de transição desligados.
    void releasingNearTheEndCompletes()
    {
        switcher->moveTBar(0.95);
        switcher->releaseTBar();

        QVERIFY(!switcher->transitioning());
        QCOMPARE(switcher->programId(), 4);
        QCOMPARE(switcher->previewId(), 1);
        QCOMPARE(engine->manualPositions.constLast(), 1.0);
        QCOMPARE(switcher->tbarHandle(), 1.0); // a barra descansa embaixo
    }

    // Bug: voltar a barra para cima não cancelava; o preview ficava meio misturado.
    void releasingNearTheStartCancels()
    {
        switcher->moveTBar(0.4);
        switcher->moveTBar(0.05);
        switcher->releaseTBar();

        QVERIFY(!switcher->transitioning());
        QCOMPARE(switcher->programId(), 1);
        QCOMPARE(switcher->previewId(), 4);
        QCOMPARE(engine->manualPositions.constLast(), 0.0);
        QCOMPARE(engine->programSource, 1);
        QCOMPARE(switcher->tbarHandle(), 0.0);
    }

    void releasingInTheMiddleHoldsAndCutCompletes()
    {
        switcher->moveTBar(0.5);
        switcher->releaseTBar();
        QVERIFY(switcher->transitioning());
        QVERIFY(!switcher->busy()); // os botões continuam ativos

        switcher->cut();

        QVERIFY(!switcher->transitioning());
        QCOMPARE(switcher->programId(), 4);
        QVERIFY(engine->startedTransitions.isEmpty()); // completou a manual, não abriu outra
    }

    // Bug: a barra pulava de volta para o topo; agora a próxima vai no sentido contrário.
    void nextManualTransitionGoesTheOtherWay()
    {
        switcher->moveTBar(1.0); // arrastou até o fim: completa na hora
        QVERIFY(!switcher->transitioning());
        QCOMPARE(switcher->tbarHandle(), 1.0);
        switcher->releaseTBar();

        switcher->moveTBar(0.7); // subindo 30%
        QVERIFY(switcher->transitioning());
        QCOMPARE(switcher->transitionPosition(), 0.3);
        QCOMPARE(switcher->tbarHandle(), 0.7);

        switcher->moveTBar(0.0);
        QVERIFY(!switcher->transitioning());
        QCOMPARE(switcher->programId(), 1); // voltou o que estava antes
        QCOMPARE(switcher->tbarHandle(), 0.0);
    }

    // Bug: chegar ao fim e mexer um pouco sem soltar começava uma transição de volta.
    void completingDuringADragWaitsForRelease()
    {
        switcher->moveTBar(1.0);
        QCOMPARE(switcher->programId(), 4);
        switcher->moveTBar(0.9); // ainda segurando, mexeu para cima
        QVERIFY(!switcher->transitioning());

        switcher->releaseTBar();
        switcher->moveTBar(0.9); // novo gesto: agora sobe 10%
        QVERIFY(switcher->transitioning());
    }

    // Bug: remover o input com a barra no meio deixava a alça desenhada no meio.
    void forgettingTheIncomingInputPutsTheBarBack()
    {
        switcher->moveTBar(0.5);
        switcher->releaseTBar();
        QSignalSpy handle(switcher, &SwitcherController::tbarHandleChanged);

        switcher->forgetInput(4);

        QVERIFY(!switcher->transitioning());
        QVERIFY(handle.count() >= 1);
        QCOMPARE(switcher->tbarHandle(), 0.0);
    }

    // Bug: duplo clique num cartão com a barra no meio punha no ar o preview antigo.
    void doubleClickTakeIsIgnoredWhileTheBarIsHeld()
    {
        switcher->moveTBar(0.5);
        switcher->releaseTBar();

        switcher->take(2);

        QVERIFY(switcher->transitioning());
        QCOMPARE(switcher->programId(), 1);
        QCOMPARE(switcher->incomingId(), 4);
    }

    void doubleClickTakePutsTheInputOnAir()
    {
        switcher->take(2);
        engine->finish();
        QCOMPARE(switcher->programId(), 2);
    }

    void automaticTransitionIsBusyAndKeepsTheBar()
    {
        switcher->quickPlay();
        QVERIFY(switcher->busy());
        switcher->moveTBar(0.5); // ignorado durante a automática
        engine->finish();
        QCOMPARE(switcher->tbarHandle(), 0.0);
    }

    // O webhook e a API dizem o que foi ao ar: um Stinger sem vídeo rodou como Fade.
    void stingerWithoutVideoIsReportedAsTheFadeThatAired()
    {
        switcher->runTransition(transitions->nameAt(StingerButton));
        QCOMPARE(switcher->activeTransition().value(QStringLiteral("kind")).toString(), QStringLiteral("Fade"));
        engine->finish();
        QCOMPARE(switcher->lastTransitionSpec().kind, TransitionKind::Fade);
        QCOMPARE(switcher->lastTransition(), transitions->nameAt(StingerButton)); // o botão apertado
    }

    // O motor não abriu o vídeo e fez um Fade: o mesmo vale.
    void engineFallbackIsReportedAsFade()
    {
        QTemporaryFile video;
        QVERIFY(video.open());
        transitions->setStingerVideo(StingerButton, video.fileName());
        engine->fallbackReason = QStringLiteral("não abriu");
        QSignalSpy active(switcher, &SwitcherController::activeTransitionChanged);
        switcher->runTransition(transitions->nameAt(StingerButton));
        QCOMPARE(engine->startedTransitions.constLast().kind, TransitionKind::Stinger);
        QCOMPARE(switcher->activeTransition().value(QStringLiteral("kind")).toString(), QStringLiteral("Fade"));
        QCOMPARE(active.count(), 2);
        engine->finish();
        QCOMPARE(switcher->lastTransitionSpec().kind, TransitionKind::Fade);
    }

    // O monitor desenha o Wipe na direção configurada, venha do botão que vier.
    void activeTransitionCarriesTheWipeDirection()
    {
        const int wipe = 2;
        transitions->setKind(wipe, QStringLiteral("Wipe"));
        transitions->setWipeDirection(wipe, QStringLiteral("down"));
        switcher->runTransition(transitions->nameAt(wipe));
        const QVariantMap active = switcher->activeTransition();
        QCOMPARE(active.value(QStringLiteral("kind")).toString(), QStringLiteral("Wipe"));
        QCOMPARE(active.value(QStringLiteral("wipeDirection")).toString(), QStringLiteral("down"));
    }

    // A função Fade da API é sempre um Fade, mesmo com o botão 1 ou o input configurados de outro jeito.
    void fadeIgnoresTheButtonsAndTheInputTransition()
    {
        transitions->setKind(0, QStringLiteral("Wipe"));
        Input welcome = *inputs->find(4);
        welcome.transition = TransitionSpec::of(TransitionKind::Merge, 900);
        inputs->setInputs({*inputs->find(1), welcome});
        switcher->fade(800);
        QCOMPARE(engine->startedTransitions.constLast().kind, TransitionKind::Fade);
        QCOMPARE(engine->startedTransitions.constLast().durationMs, 800);
    }

    void fadeToBlackTogglesAndInformsEngine()
    {
        QSignalSpy spy(switcher, &SwitcherController::fadeToBlackChanged);
        switcher->toggleFadeToBlack();
        QVERIFY(switcher->fadeToBlack());
        QVERIFY(engine->fadeToBlack);
        switcher->toggleFadeToBlack();
        QVERIFY(!switcher->fadeToBlack());
        QCOMPARE(spy.count(), 2);
    }
};

QTEST_GUILESS_MAIN(TestSwitcherController)
#include "tst_switchercontroller.moc"

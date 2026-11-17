#include "DemoProject.h"
#include "FakeEngine.h"
#include "InputModel.h"
#include "SwitcherController.h"

#include <QSignalSpy>
#include <QTest>

using namespace take;
using take::test::FakeEngine;

class TestSwitcherController : public QObject
{
    Q_OBJECT

private:
    FakeEngine *engine = nullptr;
    InputModel *inputs = nullptr;
    SwitcherController *switcher = nullptr;

private slots:
    void init()
    {
        engine = new FakeEngine(this);
        inputs = new InputModel(this);
        inputs->setInputs(makeDemoProject().inputs);
        switcher = new SwitcherController(engine, inputs, this);
        switcher->reset(1, 4); // program: Câmera Púlpito, preview: Boas-vindas
    }

    void cleanup()
    {
        delete switcher;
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
        QCOMPARE(engine->startedTransitions.constFirst().first, TransitionKind::Wipe);
        QCOMPARE(engine->startedTransitions.constFirst().second, 800);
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
        QCOMPARE(engine->startedTransitions.constFirst().first, TransitionKind::Fade);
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

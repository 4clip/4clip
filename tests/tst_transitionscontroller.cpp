#include "DemoProject.h"
#include "FakeEngine.h"
#include "InputModel.h"
#include "SwitcherController.h"
#include "TransitionsController.h"

#include <QSignalSpy>
#include <QTest>

using namespace fourclip;
using fourclip::test::FakeEngine;

namespace {

constexpr InputId Program = 1;
constexpr InputId Preview = 4;
constexpr int StingerButton = 3;
const QString ExistingVideo = QStringLiteral("/midia/stinger.mov");
const QString GoneVideo = QStringLiteral("/midia/sumiu.mov");

} // namespace

class TestTransitionsController : public QObject
{
    Q_OBJECT

private:
    FakeEngine *engine = nullptr;
    InputModel *inputs = nullptr;
    TransitionsController *transitions = nullptr;
    SwitcherController *switcher = nullptr;

    void setInputTransition(InputId id, const TransitionSpec &spec)
    {
        Input input = *inputs->find(id);
        input.transition = spec;
        inputs->replace(input);
    }

private slots:
    void init()
    {
        engine = new FakeEngine(this);
        inputs = new InputModel(this);
        inputs->setInputs(makeDemoProject().inputs);
        transitions = new TransitionsController([](const QString &file) { return file == ExistingVideo; }, this);
        switcher = new SwitcherController(engine, inputs, transitions, this);
        switcher->reset(Program, Preview);
    }

    void cleanup()
    {
        delete switcher;
        delete transitions;
        delete inputs;
        delete engine;
    }

    // ---- edição e validação ----

    void editsAreValidatedAndSignalledOnlyWhenChanged()
    {
        QSignalSpy buttonsSpy(transitions, &TransitionsController::buttonsChanged);
        QSignalSpy changedSpy(transitions, &TransitionsController::changed);

        transitions->setDuration(0, 750);
        QCOMPARE(transitions->button(0).durationMs, 750);
        QCOMPARE(buttonsSpy.count(), 1);
        QCOMPARE(changedSpy.count(), 1);

        transitions->setDuration(0, 750); // mesmo valor
        transitions->setDuration(7, 300); // botão que não existe
        transitions->setKind(0, QStringLiteral("Bogus"));
        transitions->setWipeDirection(2, QStringLiteral("diagonal"));
        QCOMPARE(buttonsSpy.count(), 1);
        QCOMPARE(changedSpy.count(), 1);

        transitions->setDuration(1, 50000);
        QCOMPARE(transitions->button(1).durationMs, TransitionSpec::MaxDurationMs);
        transitions->setKind(1, QStringLiteral("cut"));
        QCOMPARE(transitions->button(1).kind, TransitionKind::Cut);
        QCOMPARE(transitions->button(1).durationMs, 0);
        transitions->setKind(1, QStringLiteral("Fade")); // sair de Cut devolve uma duração usável
        QCOMPARE(transitions->button(1).durationMs, TransitionSpec::DefaultDurationMs);
    }

    void stingerFieldsAreEdited()
    {
        transitions->setStingerVideo(StingerButton, QStringLiteral("file:///midia/stinger.mov"));
        transitions->setCutPointUnit(StingerButton, QStringLiteral("ms"));
        transitions->setCutPoint(StingerButton, 99999);
        transitions->setStingerAudio(StingerButton, QStringLiteral("/midia/som.wav"));
        transitions->setWipeDirection(2, QStringLiteral("right"));

        const TransitionSpec stinger = transitions->button(StingerButton);
        QCOMPARE(stinger.stinger.videoPath, ExistingVideo);
        QCOMPARE(stinger.stinger.cutPointUnit, CutPointUnit::Milliseconds);
        QCOMPARE(stinger.stinger.cutPoint, StingerSettings::MaxCutPointMs);
        QCOMPARE(stinger.stinger.audioPath, QStringLiteral("/midia/som.wav"));
        QCOMPARE(transitions->button(2).wipeDirection, WipeDirection::Right);

        const QVariantMap shown = transitions->buttonsForQml().at(StingerButton).toMap();
        QCOMPARE(shown.value(QStringLiteral("videoName")).toString(), QStringLiteral("stinger.mov"));
        QCOMPARE(shown.value(QStringLiteral("needsVideo")).toBool(), false);
        QCOMPARE(shown.value(QStringLiteral("videoMissing")).toBool(), false);
    }

    void buttonsShowMissingVideo()
    {
        QVERIFY(transitions->buttonsForQml().at(StingerButton).toMap().value(QStringLiteral("needsVideo")).toBool());
        transitions->setStingerVideo(StingerButton, GoneVideo);
        QVERIFY(transitions->buttonsForQml().at(StingerButton).toMap().value(QStringLiteral("videoMissing")).toBool());
    }

    void resetIsNotAnEdit()
    {
        QSignalSpy buttonsSpy(transitions, &TransitionsController::buttonsChanged);
        QSignalSpy changedSpy(transitions, &TransitionsController::changed);

        transitions->reset(TransitionButtonList::defaults()); // igual ao atual
        QCOMPARE(buttonsSpy.count(), 0);

        TransitionButtons buttons = TransitionButtonList::defaults();
        buttons[0] = TransitionSpec::of(TransitionKind::Wipe, 600);
        transitions->reset(buttons);
        QCOMPARE(buttonsSpy.count(), 1);
        QCOMPARE(changedSpy.count(), 0);
        QCOMPARE(transitions->nameAt(0), QStringLiteral("Wipe 1"));
    }

    void setFieldUsesTheSharedVocabulary()
    {
        QSignalSpy changedSpy(transitions, &TransitionsController::changed);
        transitions->setField(0, QStringLiteral("durationMs"), 1500);
        transitions->setField(0, QStringLiteral("durationMs"), 1500); // igual: não avisa
        transitions->setField(0, QStringLiteral("inexistente"), 1);
        QCOMPARE(transitions->button(0).durationMs, 1500);
        QCOMPARE(changedSpy.count(), 1);
    }

    // ---- transição própria do input (campo "Transição ao entrar") ----

    void ownTransitionDefaultShowsFirstButton()
    {
        const QVariantMap shown = transitions->describeOwn({});
        QVERIFY(shown.value(QStringLiteral("isDefault")).toBool());
        QCOMPARE(shown.value(QStringLiteral("name")).toString(), QStringLiteral("Fade"));
        QCOMPARE(shown.value(QStringLiteral("durationMs")).toInt(), 500);
    }

    void choosingAKindStartsFromThatButton()
    {
        transitions->setStingerVideo(StingerButton, ExistingVideo);
        const QVariantMap own = transitions->editOwn({}, QStringLiteral("kind"), QStringLiteral("Stinger"));
        const TransitionSpec spec = TransitionSpec::fromMap(own);
        QCOMPARE(spec, transitions->button(StingerButton));
        QVERIFY(!transitions->describeOwn(own).value(QStringLiteral("isDefault")).toBool());

        // Sem botão do tipo: parte do botão 1 com o tipo trocado.
        const TransitionSpec cut = TransitionSpec::fromMap(transitions->editOwn({}, QStringLiteral("kind"), QStringLiteral("Cut")));
        QCOMPARE(cut.kind, TransitionKind::Cut);
        QCOMPARE(cut.durationMs, 0);
    }

    void editingOwnTransitionKeepsItValid()
    {
        const QVariantMap wipe = transitions->editOwn({}, QStringLiteral("kind"), QStringLiteral("Wipe"));
        const QVariantMap slower = transitions->editOwn(wipe, QStringLiteral("durationMs"), 99999);
        QCOMPARE(TransitionSpec::fromMap(slower).durationMs, TransitionSpec::MaxDurationMs);
        QCOMPARE(TransitionSpec::fromMap(slower).kind, TransitionKind::Wipe);
        QVERIFY(transitions->editOwn(slower, QStringLiteral("kind"), QString()).isEmpty()); // Padrão
        QVERIFY(transitions->editOwn({}, QStringLiteral("durationMs"), 900).isEmpty()); // sem tipo: segue padrão
        QVERIFY(transitions->editOwn({}, QStringLiteral("kind"), QStringLiteral("Dissolve")).isEmpty());
    }

    // ---- switcher com as transições configuradas ----

    void buttonRunsConfiguredSpec()
    {
        transitions->setWipeDirection(2, QStringLiteral("up"));
        switcher->runTransition(QStringLiteral("Wipe"));

        QCOMPARE(engine->startedTransitions.size(), 1);
        QCOMPARE(engine->startedTransitions.constFirst().kind, TransitionKind::Wipe);
        QCOMPARE(engine->startedTransitions.constFirst().wipeDirection, WipeDirection::Up);
        QCOMPARE(switcher->lastTransitionSpec().durationMs, 800);
    }

    void quickPlayUsesIncomingInputTransition()
    {
        setInputTransition(Preview, TransitionSpec::of(TransitionKind::Merge, 1500));
        switcher->quickPlay();

        QCOMPARE(engine->startedTransitions.constFirst(), TransitionSpec::of(TransitionKind::Merge, 1500));
        QCOMPARE(switcher->lastTransition(), QStringLiteral("Merge"));
    }

    void quickPlayWithoutInputTransitionUsesFirstButton()
    {
        transitions->setDuration(0, 900);
        switcher->quickPlay();
        QCOMPARE(engine->startedTransitions.constFirst(), TransitionSpec::of(TransitionKind::Fade, 900));
    }

    void takeUsesTheInputTransition()
    {
        setInputTransition(2, TransitionSpec::of(TransitionKind::Wipe, 400));
        switcher->take(2);
        QCOMPARE(engine->startedTransitions.constFirst().kind, TransitionKind::Wipe);
        QCOMPARE(engine->startedTransitions.constFirst().durationMs, 400);
    }

    void runningAButtonIgnoresInputTransition()
    {
        setInputTransition(Preview, TransitionSpec::of(TransitionKind::Merge, 1500));
        switcher->runTransition(QStringLiteral("Fade"));
        QCOMPARE(engine->startedTransitions.constFirst(), TransitionSpec::of(TransitionKind::Fade, 500));
    }

    void stingerWithMissingFileFallsBackToFadeWithWarning()
    {
        transitions->setStingerVideo(StingerButton, GoneVideo);
        QSignalSpy warningSpy(transitions, &TransitionsController::warning);

        switcher->runTransition(QStringLiteral("Stinger"));

        QCOMPARE(engine->startedTransitions.constFirst(), TransitionSpec::of(TransitionKind::Fade, 1200));
        QCOMPARE(warningSpy.count(), 1);
        QVERIFY(warningSpy.constFirst().constFirst().toString().contains(QStringLiteral("sumiu.mov")));
        QCOMPARE(switcher->lastTransition(), QStringLiteral("Stinger")); // o nome exibido não muda
    }

    void stingerWithoutVideoIsFadeWithoutWarning()
    {
        QSignalSpy warningSpy(transitions, &TransitionsController::warning);
        switcher->runTransition(QStringLiteral("Stinger"));
        QCOMPARE(engine->startedTransitions.constFirst().kind, TransitionKind::Fade);
        QCOMPARE(warningSpy.count(), 0);
    }

    void stingerWithVideoGoesToEngine()
    {
        transitions->setStingerVideo(StingerButton, ExistingVideo);
        switcher->runTransition(QStringLiteral("Stinger"));
        QCOMPARE(engine->startedTransitions.constFirst().kind, TransitionKind::Stinger);
        QCOMPARE(engine->startedTransitions.constFirst().stinger.videoPath, ExistingVideo);
    }

    void engineFallbackStillFinishesTheTransition()
    {
        engine->fallbackReason = QStringLiteral("não abriu");
        QSignalSpy fallbackSpy(engine, &Engine::transitionFallback);
        transitions->setStingerVideo(StingerButton, ExistingVideo);

        switcher->runTransition(QStringLiteral("Stinger"));
        emit engine->transitionFinished();

        QCOMPARE(fallbackSpy.count(), 1);
        QCOMPARE(switcher->programId(), Preview);
    }

    void tbarUsesCurrentConfigOfLastButton()
    {
        switcher->runTransition(QStringLiteral("Wipe"));
        emit engine->transitionFinished();
        transitions->setDuration(2, 1300);
        transitions->setWipeDirection(2, QStringLiteral("down"));

        switcher->setTBar(0.4);

        QCOMPARE(engine->manualSpecs.constLast().kind, TransitionKind::Wipe);
        QCOMPARE(engine->manualSpecs.constLast().durationMs, 1300);
        QCOMPARE(engine->manualSpecs.constLast().wipeDirection, WipeDirection::Down);
    }

    void tbarAfterInputTransitionUsesThatSpec()
    {
        setInputTransition(Preview, TransitionSpec::of(TransitionKind::Merge, 1500));
        switcher->quickPlay();
        emit engine->transitionFinished();

        switcher->setTBar(0.5);
        QCOMPARE(engine->manualSpecs.constLast(), TransitionSpec::of(TransitionKind::Merge, 1500));
    }

    void tbarAfterCutUsesFirstButton()
    {
        transitions->setKind(0, QStringLiteral("Merge"));
        switcher->cut();
        switcher->setTBar(0.5);
        QCOMPARE(engine->manualSpecs.constLast().kind, TransitionKind::Merge);
    }

    void tbarWithMissingStingerUsesFade()
    {
        transitions->setStingerVideo(StingerButton, GoneVideo);
        switcher->runTransition(QStringLiteral("Stinger"));
        emit engine->transitionFinished();

        switcher->setTBar(0.3);
        switcher->setTBar(0.6);
        QCOMPARE(engine->manualSpecs.constLast().kind, TransitionKind::Fade);
        QCOMPARE(engine->manualSpecs.constFirst(), engine->manualSpecs.constLast()); // a mesma na transição toda
    }

    void renamingTheLastButtonUpdatesLastTransition()
    {
        switcher->runTransition(QStringLiteral("Merge"));
        emit engine->transitionFinished();
        QSignalSpy lastSpy(switcher, &SwitcherController::lastTransitionChanged);
        QSignalSpy listSpy(switcher, &SwitcherController::transitionsChanged);

        transitions->setDuration(1, 1100); // mesmo nome
        QCOMPARE(lastSpy.count(), 0);
        QCOMPARE(listSpy.count(), 1);

        transitions->setKind(1, QStringLiteral("Stinger")); // vira "Stinger 1"
        QCOMPARE(lastSpy.count(), 1);
        QCOMPARE(switcher->lastTransition(), QStringLiteral("Stinger 1"));
        QVERIFY(switcher->hasTransition(QStringLiteral("stinger 2")));
        QVERIFY(switcher->hasTransition(QStringLiteral("Stinger")));
        QVERIFY(!switcher->hasTransition(QStringLiteral("Merge")));
    }

    void quickPlayTransitionFollowsPreviewInput()
    {
        QSignalSpy spy(switcher, &SwitcherController::quickPlayTransitionChanged);
        QCOMPARE(switcher->quickPlayTransition().value(QStringLiteral("name")).toString(), QStringLiteral("Fade"));

        setInputTransition(Preview, TransitionSpec::of(TransitionKind::Wipe, 900)); // propriedades do input
        QCOMPARE(spy.count(), 1);
        QCOMPARE(switcher->quickPlayTransition().value(QStringLiteral("name")).toString(), QStringLiteral("Wipe"));
        QCOMPARE(switcher->quickPlayTransition().value(QStringLiteral("durationMs")).toInt(), 900);

        switcher->selectPreview(Program + 1); // sem transição própria: volta ao botão 1
        QCOMPARE(switcher->quickPlayTransition().value(QStringLiteral("name")).toString(), QStringLiteral("Fade"));
        transitions->setDuration(1, 700); // outro botão: o Quick Play não muda
        QCOMPARE(spy.count(), 2);
        transitions->setDuration(0, 700);
        QCOMPARE(spy.count(), 3);
    }

    void unknownNameIsIgnored()
    {
        switcher->runTransition(QStringLiteral("Dissolve"));
        QVERIFY(engine->startedTransitions.isEmpty());
        QVERIFY(!switcher->transitioning());
    }
};

QTEST_MAIN(TestTransitionsController)
#include "tst_transitionscontroller.moc"

#include "BrowserInteractionController.h"
#include "DemoProject.h"
#include "FakeEngine.h"
#include "InputModel.h"
#include "MediaController.h"
#include "MemorySecretStore.h"
#include "MultiCorderController.h"
#include "OutputController.h"
#include "OverlayController.h"
#include "PageInputArea.h"
#include "ProjectSerializer.h"
#include "RecordingController.h"
#include "ReplayController.h"
#include "ShortcutController.h"
#include "ShortcutKeyFilter.h"
#include "ShortcutRunner.h"
#include "StreamingController.h"
#include "SwitcherController.h"

#include <QGuiApplication>
#include <QKeyEvent>
#include <QQuickWindow>
#include <QSettings>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>
#include <QWindow>

#include <algorithm>

using namespace fourclip;
using fourclip::test::FakeEngine;

// Atalhos: padrões, preset por cima dos gerais, conflitos, gravação de teclas e o que cada
// função faz no switcher.
class TestShortcutController : public QObject
{
    Q_OBJECT

private:
    QTemporaryDir dir;
    FakeEngine *engine = nullptr;
    InputModel *inputs = nullptr;
    TransitionsController *transitions = nullptr;
    SwitcherController *switcher = nullptr;
    OverlayController *overlays = nullptr;
    MemorySecretStore secrets;
    StreamingController *streaming = nullptr;
    RecordingController *recording = nullptr;
    OutputController *output = nullptr;
    MediaController *media = nullptr;
    MultiCorderController *multiCorder = nullptr;
    ReplayController *replay = nullptr;
    ShortcutRunner *runner = nullptr;
    QSettings *settings = nullptr;
    ShortcutController *shortcuts = nullptr;
    int settingsCount = 0;

    InputId inputAt(int row) const { return inputs->inputs().at(row).id; }

    ShortcutController *makeController()
    {
        return new ShortcutController(settings, inputs, runner, this);
    }

private slots:
    void init()
    {
        engine = new FakeEngine(this);
        inputs = new InputModel(this);
        inputs->setInputs(makeDemoProject().inputs);
        transitions = new TransitionsController(this);
        switcher = new SwitcherController(engine, inputs, transitions, this);
        overlays = new OverlayController(engine, inputs, this);
        streaming = new StreamingController(&secrets, keepChosenMix, this);
        recording = new RecordingController([] { return QStringLiteral("Evento"); }, {}, keepChosenMix, this);
        recording->update({{QStringLiteral("folder"), dir.path()}});
        output = new OutputController(engine, streaming, recording, this);
        media = new MediaController(engine, inputs, this);
        multiCorder = new MultiCorderController({engine, inputs, recording, output}, this);
        replay = new ReplayController(engine, recording, this);
        runner = new ShortcutRunner({inputs, switcher, overlays, output, media, nullptr, multiCorder, replay}, this);
        settings = new QSettings(dir.filePath(QStringLiteral("s%1.ini").arg(++settingsCount)), QSettings::IniFormat, this);
        shortcuts = makeController();
    }

    void cleanup()
    {
        delete shortcuts;
        delete runner;
        delete replay;
        delete multiCorder;
        delete media;
        delete output;
        delete recording;
        delete streaming;
        delete overlays;
        delete switcher;
        delete inputs;
        delete settings;
        delete engine;
    }

    void startsWithTheDefaults()
    {
        QCOMPARE(shortcuts->shortcuts().size(), Shortcut::defaults().size());
        QCOMPARE(shortcuts->keysFor(QStringLiteral("cut")), ShortcutController::keysText(QStringLiteral("Space")));
        QVERIFY(!shortcuts->keysFor(QStringLiteral("fadeToBlack")).isEmpty());
    }

    void digitSendsThatGridPositionToPreview()
    {
        QVERIFY(shortcuts->handleKey(QStringLiteral("2")));
        QCOMPARE(switcher->previewId(), inputAt(1));
    }

    void positionOutsideTheGridDoesNothing()
    {
        const InputId before = switcher->previewId();
        Shortcut far{QStringLiteral("x"), QStringLiteral("F9"), Shortcut::Action::PreviewInput, 99, NoInput, {}, false, {}};
        QVERIFY(!runner->run(far));
        QCOMPARE(switcher->previewId(), before);
    }

    void unknownKeysAreNotUsed()
    {
        QVERIFY(!shortcuts->handleKey(QStringLiteral("Ctrl+Alt+F12")));
    }

    void suspendedIgnoresShortcutsButStillRecords()
    {
        shortcuts->setSuspended(true);
        QVERIFY(!shortcuts->handleKey(QStringLiteral("2")));
        shortcuts->startRecording();
        QVERIFY(shortcuts->handleKey(QStringLiteral("Ctrl+K")));
        QVERIFY(!shortcuts->recording());
        QCOMPARE(shortcuts->recordedKeys(), QStringLiteral("Ctrl+K"));
    }

    void escapeCancelsRecording()
    {
        shortcuts->startRecording();
        QVERIFY(shortcuts->handleKey(QStringLiteral("Esc")));
        QVERIFY(!shortcuts->recording());
        QVERIFY(shortcuts->recordedKeys().isEmpty());
    }

    void recordedKeyDoesNotRunTheShortcut()
    {
        const InputId before = switcher->previewId();
        shortcuts->startRecording();
        shortcuts->handleKey(QStringLiteral("2"));
        QCOMPARE(switcher->previewId(), before);
    }

    void presetShortcutWinsOverGlobal()
    {
        Shortcut preset{QStringLiteral("p"), QStringLiteral("2"), Shortcut::Action::PreviewInput, 0, inputAt(3), {}, false, {}};
        shortcuts->reset({preset});
        shortcuts->handleKey(QStringLiteral("2"));
        QCOMPARE(switcher->previewId(), inputAt(3));
        QVERIFY(shortcuts->presetShortcuts().constFirst().presetScoped);
    }

    void conflictNamesTheOtherFunction()
    {
        QVERIFY(!shortcuts->conflictFor(QStringLiteral("Space"), {}).isEmpty());
        QVERIFY(shortcuts->conflictFor(QStringLiteral("Space"), QStringLiteral("cut")).isEmpty());
        QVERIFY(shortcuts->conflictFor(QStringLiteral("F7"), {}).isEmpty());
    }

    void addRejectsIncompleteShortcuts()
    {
        QVERIFY(shortcuts->add({{QStringLiteral("action"), QStringLiteral("cut")}}).isEmpty());
        QVERIFY(shortcuts->add({{QStringLiteral("keys"), QStringLiteral("F7")},
                                {QStringLiteral("action"), QStringLiteral("previewInput")}})
                    .isEmpty());
        QVERIFY(shortcuts->add({{QStringLiteral("keys"), QStringLiteral("F7")},
                                {QStringLiteral("action"), QStringLiteral("nada")}})
                    .isEmpty());
        QVERIFY(shortcuts->add({{QStringLiteral("keys"), QStringLiteral("F7")},
                                {QStringLiteral("action"), QStringLiteral("previewInput")},
                                {QStringLiteral("input"), 9999}})
                    .isEmpty());
    }

    void globalShortcutsSurviveRestart()
    {
        const QString id = shortcuts->add({{QStringLiteral("keys"), QStringLiteral("F7")},
                                           {QStringLiteral("action"), QStringLiteral("fadeToBlack")}});
        QVERIFY(!id.isEmpty());
        shortcuts->remove(QStringLiteral("cut"));
        settings->sync();
        std::unique_ptr<ShortcutController> again(makeController());
        QVERIFY(!again->conflictFor(QStringLiteral("F7"), {}).isEmpty());
        QVERIFY(again->conflictFor(QStringLiteral("Space"), {}).isEmpty());
    }

    void specificInputGoesToThePreset()
    {
        const QString id = shortcuts->add({{QStringLiteral("keys"), QStringLiteral("F8")},
                                           {QStringLiteral("action"), QStringLiteral("takeInput")},
                                           {QStringLiteral("input"), inputAt(2)}});
        QVERIFY(!id.isEmpty());
        QCOMPARE(shortcuts->presetShortcuts().size(), 1);
        // Outro preset aberto: o atalho não vale mais.
        shortcuts->reset({});
        QVERIFY(!shortcuts->handleKey(QStringLiteral("F8")));
    }

    void updateChangesKeysAndScope()
    {
        QVERIFY(shortcuts->update(QStringLiteral("ftb"), {{QStringLiteral("keys"), QStringLiteral("F2")},
                                                          {QStringLiteral("presetScoped"), true}}));
        QCOMPARE(shortcuts->presetShortcuts().size(), 1);
        QCOMPARE(shortcuts->presetShortcuts().constFirst().keys, QStringLiteral("F2"));
        QVERIFY(shortcuts->conflictFor(QStringLiteral("B"), {}).isEmpty());
        QCOMPARE(shortcuts->shortcuts().size(), Shortcut::defaults().size());
    }

    void updateKeepsTheShortcutWhenInvalid()
    {
        QVERIFY(!shortcuts->update(QStringLiteral("ftb"), {{QStringLiteral("keys"), QString()}}));
        QVERIFY(!shortcuts->conflictFor(QStringLiteral("B"), {}).isEmpty());
    }

    void restoreDefaultsBringsBackRemoved()
    {
        shortcuts->remove(QStringLiteral("cut"));
        shortcuts->restoreDefaults();
        QVERIFY(!shortcuts->conflictFor(QStringLiteral("Space"), {}).isEmpty());
    }

    void presetShortcutsRoundTripInTheFile()
    {
        Project project = makeDemoProject();
        project.shortcuts = {{QStringLiteral("p"), QStringLiteral("F3"), Shortcut::Action::CutInput, 0, inputAt(1), {}, true, {}}};
        Project loaded;
        QString error;
        QVERIFY(ProjectSerializer::fromJson(ProjectSerializer::toJson(project), &loaded, &error, nullptr));
        QCOMPARE(loaded.shortcuts, project.shortcuts);
    }

    void transitionShortcutsUseButtonNamesAndOldKindNames()
    {
        transitions->setButton(1, TransitionSpec::of(TransitionKind::Stinger, 700));
        switcher->reset(inputAt(0), inputAt(1));
        const auto transitionShortcut = [](const QString &name) {
            return Shortcut{QStringLiteral("t"), QStringLiteral("F5"), Shortcut::Action::Transition, 0, NoInput, name, false, {}};
        };
        // "Stinger" gravado antes da numeração = o primeiro Stinger ("Stinger 1").
        QVERIFY(runner->run(transitionShortcut(QStringLiteral("Stinger"))));
        QCOMPARE(engine->startedTransitions.constLast().durationMs, 700);
        QCOMPARE(switcher->lastTransition(), QStringLiteral("Stinger 1"));
        engine->finish();
        QVERIFY(runner->run(transitionShortcut(QStringLiteral("stinger 2"))));
        QCOMPARE(switcher->lastTransition(), QStringLiteral("Stinger 2"));
        engine->finish();
        // O Merge virou Stinger: o atalho dele não faz nada e não consome a tecla.
        const int started = int(engine->startedTransitions.size());
        QVERIFY(!runner->run(transitionShortcut(QStringLiteral("Merge"))));
        QCOMPARE(int(engine->startedTransitions.size()), started);
    }

    void overlayTogglesThePreviewInput()
    {
        switcher->selectPreview(inputAt(2));
        QVERIFY(shortcuts->handleKey(QStringLiteral("Meta+1")));
        QCOMPARE(overlays->channels()[0], inputAt(2));
        QVERIFY(shortcuts->handleKey(QStringLiteral("Meta+1")));
        QCOMPARE(overlays->channels()[0], NoInput);
    }

    void stoppingRecordingAsksFirst()
    {
        QSignalSpy asked(shortcuts, &ShortcutController::stopConfirmationRequested);
        shortcuts->handleKey(QStringLiteral("Ctrl+Shift+R"));
        QVERIFY(output->recording());
        shortcuts->handleKey(QStringLiteral("Ctrl+Shift+R"));
        QVERIFY(output->recording());
        QCOMPARE(asked.size(), 1);
        QCOMPARE(asked.constFirst().constFirst().toString(), QStringLiteral("recording"));
    }

    void questionMarkOpensTheCheatSheet()
    {
        QSignalSpy asked(shortcuts, &ShortcutController::cheatSheetRequested);
        QVERIFY(shortcuts->handleKey(QStringLiteral("?")));
        QCOMPARE(asked.size(), 1);
    }

    // Bug: fechar as Configurações gravando deixava a gravação ligada e o próximo Espaço não cortava.
    void closingTheDialogStopsRecording()
    {
        shortcuts->setSuspended(true);
        shortcuts->startRecording();
        shortcuts->setSuspended(false);
        QVERIFY(!shortcuts->recording());
        const InputId before = switcher->previewId();
        QVERIFY(shortcuts->handleKey(QStringLiteral("2")));
        QVERIFY(switcher->previewId() != before);
    }

    void wantsOnlyActiveShortcutsOrRecording()
    {
        QVERIFY(shortcuts->wants(QStringLiteral("Space")));
        QVERIFY(!shortcuts->wants(QStringLiteral("Ctrl+Alt+F12")));
        shortcuts->setSuspended(true);
        QVERIFY(!shortcuts->wants(QStringLiteral("Space")));
        shortcuts->startRecording();
        QVERIFY(shortcuts->wants(QStringLiteral("Esc")));
    }

    // Bug: editar o CUT gravava number=1 e o botão perdia a dica do atalho.
    void editingKeepsTheButtonHint()
    {
        QVERIFY(shortcuts->update(QStringLiteral("cut"), {{QStringLiteral("keys"), QStringLiteral("F5")},
                                                          {QStringLiteral("number"), 1}}));
        QCOMPARE(shortcuts->keysFor(QStringLiteral("cut")), ShortcutController::keysText(QStringLiteral("F5")));
    }

    void updateKeepsThePosition()
    {
        const QString firstId = shortcuts->shortcuts().constFirst().toMap().value(QStringLiteral("id")).toString();
        QVERIFY(shortcuts->update(firstId, {{QStringLiteral("keys"), QStringLiteral("F6")}}));
        QCOMPARE(shortcuts->shortcuts().constFirst().toMap().value(QStringLiteral("id")).toString(), firstId);
    }

    // Bug: o mesmo id no geral e no preset fazia remover um apagar os dois.
    void sameIdInBothScopesAreIndependent()
    {
        QVERIFY(shortcuts->update(QStringLiteral("cut"), {{QStringLiteral("presetScoped"), true}}));
        shortcuts->restoreDefaults();
        shortcuts->remove(QStringLiteral("cut"));
        QCOMPARE(shortcuts->presetShortcuts().size(), 1);
        QCOMPARE(shortcuts->shortcuts().size(), Shortcut::defaults().size());
    }

    void presetIdsCollidingWithGlobalAreRenamed()
    {
        Shortcut copy{QStringLiteral("cut"), QStringLiteral("F4"), Shortcut::Action::Cut, 0, NoInput, {}, true, {}};
        shortcuts->reset({copy});
        QVERIFY(shortcuts->presetShortcuts().constFirst().id != QStringLiteral("cut"));
    }

    void overlayChannelMustExist()
    {
        const QVariantMap base{{QStringLiteral("keys"), QStringLiteral("F9")},
                               {QStringLiteral("action"), QStringLiteral("overlayToggle")},
                               {QStringLiteral("input"), inputAt(0)}};
        QVariantMap noChannel = base;
        QVERIFY(shortcuts->add(noChannel).isEmpty());
        QVariantMap far = base;
        far.insert(QStringLiteral("number"), 15);
        QVERIFY(shortcuts->add(far).isEmpty());
        QVariantMap retired = base; // o OV4 dos presets antigos
        retired.insert(QStringLiteral("number"), LegacyOverlayChannelCount);
        QVERIFY(shortcuts->add(retired).isEmpty());
        QVariantMap ok = base;
        ok.insert(QStringLiteral("number"), 2);
        QVERIFY(!shortcuts->add(ok).isEmpty());
    }

    // Bug: um id de input reaproveitado herdava o atalho do input apagado.
    void removedInputTakesItsShortcutsAlong()
    {
        const InputId last = inputs->inputs().constLast().id;
        QVERIFY(!shortcuts->add({{QStringLiteral("keys"), QStringLiteral("F8")},
                                 {QStringLiteral("action"), QStringLiteral("cutInput")},
                                 {QStringLiteral("input"), last}})
                     .isEmpty());
        QVERIFY(inputs->remove(last));
        QVERIFY(shortcuts->presetShortcuts().isEmpty());
    }

    // Bug: o Esc da gravação fechava o diálogo (atalho do popup) antes de chegar ao gravador.
    void recordingClaimsKeysBeforeFixedShortcuts()
    {
        ShortcutKeyFilter filter(shortcuts);
        qApp->installEventFilter(&filter);
        QWindow window;
        QKeyEvent idle(QEvent::ShortcutOverride, Qt::Key_F12, Qt::NoModifier);
        idle.ignore();
        QCoreApplication::sendEvent(&window, &idle);
        QVERIFY(!idle.isAccepted());

        shortcuts->startRecording();
        QKeyEvent escape(QEvent::ShortcutOverride, Qt::Key_Escape, Qt::NoModifier);
        escape.ignore();
        QCoreApplication::sendEvent(&window, &escape);
        QVERIFY(escape.isAccepted());
        QKeyEvent press(QEvent::KeyPress, Qt::Key_Escape, Qt::NoModifier);
        QCoreApplication::sendEvent(&window, &press);
        QVERIFY(!shortcuts->recording());
        qApp->removeEventFilter(&filter);
    }

    // Bug: digitar na página do modo Interagir disparava os atalhos do switcher ("2" ia ao
    // preview, Espaço cortava, B fazia fade to black) e a página não recebia a tecla.
    void focusedPageKeepsEveryKey()
    {
        ShortcutKeyFilter filter(shortcuts);
        qApp->installEventFilter(&filter);
        QQuickWindow window;
        window.resize(320, 180);
        PageInputArea page(window.contentItem());
        page.setSize({320, 180});
        window.show();
        QVERIFY(QTest::qWaitForWindowActive(&window));
        page.forceActiveFocus();
        QCOMPARE(QGuiApplication::focusObject(), &page);
        const InputId preview = switcher->previewId();
        QVERIFY(preview != inputAt(1));

        QKeyEvent digit(QEvent::KeyPress, Qt::Key_2, Qt::NoModifier, QStringLiteral("2"));
        QCoreApplication::sendEvent(&window, &digit);
        QKeyEvent override(QEvent::ShortcutOverride, Qt::Key_Space, Qt::NoModifier, QStringLiteral(" "));
        override.ignore();
        QCoreApplication::sendEvent(&page, &override); // nenhum atalho fixo pega a tecla antes
        QVERIFY(override.isAccepted());
        QCOMPARE(switcher->previewId(), preview);

        QQuickItem other(window.contentItem());
        other.forceActiveFocus(); // fora da página, o atalho volta a valer
        QCOMPARE(QGuiApplication::focusObject(), &other);
        QKeyEvent again(QEvent::KeyPress, Qt::Key_2, Qt::NoModifier, QStringLiteral("2"));
        QCoreApplication::sendEvent(&window, &again);
        QCOMPARE(switcher->previewId(), inputAt(1));
        qApp->removeEventFilter(&filter);
    }

    void reservedKeysAreReportedAsConflict()
    {
        QVERIFY(!shortcuts->conflictFor(QStringLiteral("Ctrl+S"), {}).isEmpty());
        // Configurações pelo menu do sistema (Ctrl+, / ⌘,).
        QVERIFY(!shortcuts->conflictFor(QStringLiteral("Ctrl+,"), {}).isEmpty());
    }

    void f9SavesTheReplay()
    {
        QCOMPARE(shortcuts->keysFor(QStringLiteral("saveReplay")), ShortcutController::keysText(QStringLiteral("F9")));
        recording->update({{QStringLiteral("replayEnabled"), true}});
        QVERIFY(shortcuts->handleKey(QStringLiteral("F9")));
        QCOMPARE(engine->replaySaves.size(), 1);
    }

    void multiCorderHasNoDefaultKeyAndStoppingAsksFirst()
    {
        QVERIFY(shortcuts->keysFor(QStringLiteral("toggleMultiCorder")).isEmpty());
        multiCorder->setMarked(inputAt(0), true);
        Shortcut toggle;
        toggle.action = Shortcut::Action::ToggleMultiCorder;
        QVERIFY(runner->run(toggle));
        QVERIFY(multiCorder->active());
        QSignalSpy asked(runner, &ShortcutRunner::stopConfirmationRequested);
        QVERIFY(runner->run(toggle));
        QCOMPARE(asked.size(), 1);
        QCOMPARE(asked.first().first().toString(), QStringLiteral("multiCorder"));
        QVERIFY(multiCorder->active());
    }

    // Home = Reiniciar: o que está no ar (aqui, uma Lista no 3º item) volta ao primeiro.
    void homeTakesTheInputOnAirBackToTheFirstItem()
    {
        QCOMPARE(shortcuts->keysFor(QStringLiteral("firstItem")), ShortcutController::keysText(QStringLiteral("Home")));
        const auto list = std::find_if(inputs->inputs().cbegin(), inputs->inputs().cend(),
                                       [](const Input &input) { return input.kind == InputKind::List; });
        QVERIFY(list != inputs->inputs().cend());
        switcher->reset(list->id, NoInput);
        inputs->setSequencePosition(list->id, 2, 5);
        QVERIFY(shortcuts->handleKey(QStringLiteral("Home")));
        QCOMPARE(engine->sequenceSteps.constLast(), qMakePair(list->id, -2));
    }

    void newFunctionsAppearInTheEditor()
    {
        QStringList names;
        for (const QVariant &action : shortcuts->actions())
            names.append(action.toMap().value(QStringLiteral("action")).toString());
        QVERIFY(names.contains(QStringLiteral("saveReplay")));
        QVERIFY(names.contains(QStringLiteral("toggleMultiCorder")));
        QVERIFY(names.contains(QStringLiteral("firstItem")));
        QVERIFY(!names.contains(QStringLiteral("pluginAction")));
    }

    void keyEventsBecomePortableText()
    {
        const QKeyEvent keypad(QEvent::KeyPress, Qt::Key_3, Qt::KeypadModifier, QStringLiteral("3"));
        QCOMPARE(ShortcutKeyFilter::keysOf(keypad), QStringLiteral("3"));
        const QKeyEvent command(QEvent::KeyPress, Qt::Key_L, Qt::ControlModifier | Qt::ShiftModifier);
        QCOMPARE(ShortcutKeyFilter::keysOf(command), QStringLiteral("Ctrl+Shift+L"));
        const QKeyEvent shiftAlone(QEvent::KeyPress, Qt::Key_Shift, Qt::ShiftModifier);
        QVERIFY(ShortcutKeyFilter::keysOf(shiftAlone).isEmpty());
        const QKeyEvent question(QEvent::KeyPress, Qt::Key_Question, Qt::ShiftModifier, QStringLiteral("?"));
        QCOMPARE(ShortcutKeyFilter::keysOf(question), QStringLiteral("?"));
        const QKeyEvent keypadEnter(QEvent::KeyPress, Qt::Key_Enter, Qt::KeypadModifier);
        QCOMPARE(ShortcutKeyFilter::keysOf(keypadEnter), QStringLiteral("Return"));
        const QKeyEvent repeat(QEvent::KeyPress, Qt::Key_Space, Qt::NoModifier, QStringLiteral(" "), true);
        QVERIFY(ShortcutKeyFilter::keysOf(repeat).isEmpty());
    }
};

QTEST_MAIN(TestShortcutController)
#include "tst_shortcutcontroller.moc"

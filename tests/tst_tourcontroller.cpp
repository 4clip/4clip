#include "DemoProject.h"
#include "FakeEngine.h"
#include "InputsController.h"
#include "InputModel.h"
#include "OverlayController.h"
#include "PresetFiles.h"
#include "PresetsController.h"
#include "SwitcherController.h"
#include "TourController.h"
#include "TourProgress.h"
#include "TourRehearsal.h"
#include "TrainingMode.h"
#include "TrainingProject.h"
#include "TrainingSession.h"
#include "TransitionsController.h"

#include <QSettings>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>

#include <memory>

using namespace take;
using take::test::FakeEngine;

// Tour do primeiro evento: cada passo de ação avança com a ação certa (e só com ela), voltar não
// desfaz, ação feita antes pula o passo, e o modo treino entra e sai devolvendo o preset de antes.
class TestTourController : public QObject
{
    Q_OBJECT

private:
    std::unique_ptr<QTemporaryDir> dir;
    std::unique_ptr<QSettings> settings;
    FakeEngine *engine = nullptr;
    InputModel *inputs = nullptr;
    TransitionsController *transitions = nullptr;
    SwitcherController *switcher = nullptr;
    OverlayController *overlays = nullptr;
    PresetsController *presets = nullptr;
    TrainingMode *mode = nullptr;
    TrainingSession *session = nullptr;
    TourProgress *progress = nullptr;
    TourController *tour = nullptr;
    Project current;
    bool onAir = false;

    Project snapshot() const
    {
        Project project = current;
        project.inputs = inputs->inputs();
        project.program = switcher->programId();
        project.preview = switcher->previewId();
        project.overlays = overlays->channels();
        return project;
    }

    void open(const Project &project)
    {
        current = project;
        inputs->setInputs(project.inputs);
        switcher->reset(project.program, project.preview);
        overlays->reset(project.overlays);
    }

    InputId add(InputKind::Value kind, const QString &name)
    {
        Input input;
        input.id = inputs->nextId();
        input.kind = kind;
        input.name = name;
        inputs->append(input);
        return input.id;
    }

    PresetsController::Hooks hooks()
    {
        return {[this] { return snapshot(); },
                [this](const Project &project) { open(project); },
                [this](const QString &name, const QString &description) {
                    current.name = name;
                    current.description = description;
                }};
    }

    QString savedPreset()
    {
        const QString file = dir->filePath(QStringLiteral("domingo.take"));
        if (!presets->saveAs(file, QStringLiteral("Domingo"), {}))
            return {};
        return file;
    }

    // Do começo até o passo `step` (0 a 8), fazendo cada ação de verdade.
    struct Made
    {
        InputId camera = NoInput;
        InputId title = NoInput;
    };
    Made walkTo(int step)
    {
        Made made;
        tour->start();
        if (step >= TourSteps::AddCamera)
            tour->next();
        if (step >= TourSteps::AddTitle)
            made.camera = add(InputKind::Camera, QStringLiteral("Câmera Púlpito"));
        if (step >= TourSteps::CameraToPreview)
            made.title = add(InputKind::Title, QStringLiteral("Pregador"));
        if (step >= TourSteps::CameraToProgram)
            switcher->selectPreview(made.camera);
        if (step >= TourSteps::ProgramInfo)
            switcher->cut();
        if (step >= TourSteps::TitleOverlay)
            tour->next();
        if (step >= TourSteps::RecordAndStream)
            overlays->toggle(0, made.title);
        if (step >= TourSteps::Finish)
            tour->next();
        return made;
    }

private slots:
    void init()
    {
        dir = std::make_unique<QTemporaryDir>();
        settings = std::make_unique<QSettings>(dir->filePath(QStringLiteral("settings.ini")), QSettings::IniFormat);
        engine = new FakeEngine(this);
        inputs = new InputModel(this);
        transitions = new TransitionsController(this);
        switcher = new SwitcherController(engine, inputs, transitions, this);
        overlays = new OverlayController(engine, inputs, this);
        presets = new PresetsController(PresetHistory(settings.get()), hooks(), this);
        mode = new TrainingMode(this);
        onAir = false;
        presets->setTrainingMode(mode);
        session = new TrainingSession({presets,
                                       mode,
                                       [this] { return snapshot(); },
                                       [this] { return onAir; },
                                       [this](const QString &name, const QString &description) {
                                           current.name = name;
                                           current.description = description;
                                       }},
                                      this);
        progress = new TourProgress({inputs, switcher, overlays}, this);
        tour = new TourController(session, progress, this);
        connect(presets, &PresetsController::aboutToReplace, tour, &TourController::abandon);
        open(makeDemoProject());
    }

    void cleanup()
    {
        delete tour;
        delete progress;
        delete session;
        delete mode;
        delete presets;
        delete overlays;
        delete switcher;
        delete transitions;
        delete inputs;
        delete engine;
        settings.reset();
        dir.reset();
    }

    void startOpensTheTrainingPresetInMemory()
    {
        QSignalSpy active(tour, &TourController::activeChanged);
        QVERIFY(tour->start());
        QVERIFY(tour->active());
        QVERIFY(mode->active());
        QCOMPARE(active.count(), 1);
        QCOMPARE(tour->step(), int(TourSteps::Intro));
        QCOMPARE(tour->kind(), TourController::InfoStep);
        QVERIFY(tour->target().isEmpty());
        QCOMPARE(inputs->count(), 0);
        QCOMPARE(current.name, QStringLiteral("Treino · primeiro evento"));
        QVERIFY(presets->currentPath().isEmpty());
        QVERIFY(presets->recent().isEmpty()); // fora dos recentes
    }

    void refusesToStartWithSomethingOnAir()
    {
        const int demoInputs = inputs->count();
        onAir = true;
        QSignalSpy refused(session, &TrainingSession::refused);
        QSignalSpy tourRefused(tour, &TourController::refused); // a tela que pediu fecha e mostra o aviso
        QVERIFY(!tour->start());
        QVERIFY(!tour->active());
        QVERIFY(!mode->active());
        QCOMPARE(refused.count(), 1);
        QCOMPARE(tourRefused.count(), 1);
        QCOMPARE(inputs->count(), demoInputs);
    }

    void infoStepAdvancesWithNextButActionStepDoesNot()
    {
        tour->start();
        tour->next();
        QCOMPARE(tour->step(), int(TourSteps::AddCamera));
        QCOMPARE(tour->kind(), TourController::ActionStep);
        QCOMPARE(tour->target(), QStringLiteral("addInput"));
        tour->next(); // a câmera ainda não foi adicionada
        QCOMPARE(tour->step(), int(TourSteps::AddCamera));
    }

    void addingACameraAdvancesButATitleDoesNot()
    {
        walkTo(TourSteps::AddCamera);
        add(InputKind::Image, QStringLiteral("Logo"));
        QCOMPARE(tour->step(), int(TourSteps::AddCamera));
        add(InputKind::Camera, QStringLiteral("Câmera Púlpito"));
        QCOMPARE(tour->step(), int(TourSteps::AddTitle));
    }

    void addingATitleAdvances()
    {
        walkTo(TourSteps::AddTitle);
        add(InputKind::Camera, QStringLiteral("Câmera Geral"));
        QCOMPARE(tour->step(), int(TourSteps::AddTitle));
        add(InputKind::Title, QStringLiteral("Pregador"));
        QCOMPARE(tour->step(), int(TourSteps::CameraToPreview));
    }

    void cameraInPreviewAdvancesButTitleDoesNot()
    {
        const Made made = walkTo(TourSteps::CameraToPreview);
        switcher->selectPreview(made.title);
        QCOMPARE(tour->step(), int(TourSteps::CameraToPreview));
        switcher->selectPreview(made.camera);
        QCOMPARE(tour->step(), int(TourSteps::CameraToProgram));
    }

    void cameraOnProgramAdvancesToTheProgramInfo()
    {
        walkTo(TourSteps::CameraToProgram);
        switcher->cut();
        QCOMPARE(tour->step(), int(TourSteps::ProgramInfo));
        QCOMPARE(tour->kind(), TourController::InfoStep);
        QCOMPARE(tour->target(), QStringLiteral("program"));
    }

    void titleOnOverlayOneAdvancesOtherChannelsDoNot()
    {
        const Made made = walkTo(TourSteps::TitleOverlay);
        QCOMPARE(tour->step(), int(TourSteps::TitleOverlay));
        overlays->toggle(1, made.title);
        overlays->toggle(0, made.camera);
        QCOMPARE(tour->step(), int(TourSteps::TitleOverlay));
        overlays->toggle(0, made.title);
        QCOMPARE(tour->step(), int(TourSteps::RecordAndStream));
    }

    void reachingTheEndCompletesTheTour()
    {
        QSignalSpy completed(tour, &TourController::completed);
        walkTo(TourSteps::Finish);
        QCOMPARE(tour->step(), int(TourSteps::Finish));
        QCOMPARE(tour->kind(), TourController::FinalStep);
        QCOMPARE(completed.count(), 1);
        tour->next(); // não passa do fim
        QCOMPARE(tour->step(), int(TourSteps::Finish));
    }

    void actionsDoneEarlySkipTheirSteps()
    {
        tour->start();
        add(InputKind::Camera, QStringLiteral("Câmera Púlpito"));
        add(InputKind::Title, QStringLiteral("Pregador"));
        QCOMPARE(tour->step(), int(TourSteps::Intro)); // a apresentação espera o "Entendi"
        tour->next();
        QCOMPARE(tour->step(), int(TourSteps::CameraToPreview));
    }

    void cutDirectCountsAsPreviewToo()
    {
        const Made made = walkTo(TourSteps::CameraToPreview);
        switcher->cutDirect(made.camera);
        QCOMPARE(tour->step(), int(TourSteps::ProgramInfo));
    }

    void backKeepsWhatWasDone()
    {
        walkTo(TourSteps::AddTitle);
        tour->back();
        QCOMPARE(tour->step(), int(TourSteps::AddCamera));
        QVERIFY(tour->actionDone());
        QCOMPARE(inputs->countOfKind(InputKind::Camera), 1); // voltar não desfaz
        tour->next();
        QCOMPARE(tour->step(), int(TourSteps::AddTitle));
        tour->back();
        tour->back();
        tour->back(); // não passa do começo
        QCOMPARE(tour->step(), int(TourSteps::Intro));
    }

    void leaveReturnsToThePreviousPreset()
    {
        const int demoInputs = inputs->count();
        const QString file = savedPreset();
        QVERIFY(!file.isEmpty());
        QSignalSpy presetsScreen(tour, &TourController::presetsRequested);
        walkTo(TourSteps::CameraToPreview);

        tour->leave();
        QVERIFY(!tour->active());
        QVERIFY(!mode->active());
        QCOMPARE(presets->currentPath(), file);
        QCOMPARE(inputs->count(), demoInputs);
        QCOMPARE(current.name, QStringLiteral("Domingo"));
        QCOMPARE(presetsScreen.count(), 0);
    }

    void leaveWithoutAPresetFileAsksForThePresetsScreen()
    {
        const int demoInputs = inputs->count();
        QSignalSpy presetsScreen(tour, &TourController::presetsRequested);
        tour->start();
        tour->leave();
        QCOMPARE(presetsScreen.count(), 1);
        QCOMPARE(inputs->count(), demoInputs); // o projeto sem arquivo também volta
        QVERIFY(presets->currentPath().isEmpty());
    }

    void finishLeavesTrainingAndAsksForANewPreset()
    {
        QSignalSpy newPreset(tour, &TourController::newPresetRequested);
        walkTo(TourSteps::Finish);
        tour->finish();
        QVERIFY(!tour->active());
        QVERIFY(!mode->active());
        QCOMPARE(newPreset.count(), 1);
    }

    void actionsAfterLeavingAreIgnored()
    {
        tour->start();
        tour->next();
        tour->leave();
        const int step = tour->step();
        add(InputKind::Camera, QStringLiteral("Câmera Púlpito"));
        QCOMPARE(tour->step(), step);
        QVERIFY(!tour->active());
    }

    void openingAPresetMidTourKeepsIt()
    {
        const QString file = savedPreset();
        tour->start();
        QVERIFY(presets->openPreset(file));
        QVERIFY(!tour->active());
        QVERIFY(!mode->active());
        QCOMPARE(presets->currentPath(), file);
        QCOMPARE(current.name, QStringLiteral("Domingo"));
    }

    // Cmd+O e um modelo no meio do tour: o preset novo fica, sem modo treino, e sair do tour
    // depois não o troca pelo de antes.
    void newPresetFromTemplateMidTourEndsTraining()
    {
        walkTo(TourSteps::CameraToPreview);
        presets->newFromTemplate(QStringLiteral("empty"));
        QVERIFY(!tour->active());
        QVERIFY(!mode->active());
        add(InputKind::Camera, QStringLiteral("Câmera Geral"));
        const int inputsNow = inputs->count();
        tour->leave(); // já saiu: nada muda
        QCOMPARE(inputs->count(), inputsNow);
    }

    // Quem ouve `opened` (webhook preset.loaded) já encontra o treino desligado.
    void openingAPresetMidTourEndsTrainingBeforeItsListeners()
    {
        const QString file = savedPreset();
        tour->start();
        bool trainingWhenOpened = true;
        const QMetaObject::Connection listener
            = connect(presets, &PresetsController::opened, this, [&] { trainingWhenOpened = mode->active(); });
        QVERIFY(presets->openPreset(file));
        disconnect(listener);
        QVERIFY(!trainingWhenOpened);
    }

    // O preset de treino não vai para arquivo nenhum, nem num "Salvar como" por cima de um preset.
    void trainingPresetIsNeverSaved()
    {
        const QString file = savedPreset();
        tour->start();
        QSignalSpy refused(mode, &TrainingMode::refused);
        QVERIFY(!presets->save());
        QVERIFY(!presets->saveAs(file, QStringLiteral("Treino"), {}));
        QCOMPARE(refused.count(), 2);
        QVERIFY(presets->currentPath().isEmpty());
        QCOMPARE(presets->recent().size(), 1);
        Project stored;
        QString error;
        QVERIFY(PresetFiles::load(file, &stored, &error));
        QCOMPARE(stored.name, QStringLiteral("Domingo"));
    }

    // Com salvamento automático (o padrão), o preset de antes é salvo ao começar: fechar o Take
    // no meio do tour não perde a alteração feita antes dele.
    void startSavesThePreviousPresetFirst()
    {
        const QString file = savedPreset();
        const int demoInputs = inputs->count();
        add(InputKind::Camera, QStringLiteral("Câmera Nova"));
        QVERIFY(tour->start());
        Project stored;
        QString error;
        QVERIFY(PresetFiles::load(file, &stored, &error));
        QCOMPARE(stored.inputs.size(), demoInputs + 1);
    }

    // Links do último passo: sai do treino antes, para a configuração ir para o preset de verdade.
    void linkLeavesTrainingBeforeAskingForSettings()
    {
        const QString file = savedPreset();
        walkTo(TourSteps::Finish);
        QSignalSpy settingsPage(tour, &TourController::settingsRequested);
        tour->openLink(QStringLiteral("transmissao"));
        QVERIFY(!tour->active());
        QVERIFY(!mode->active());
        QCOMPARE(presets->currentPath(), file);
        QCOMPARE(settingsPage.count(), 1);
        QCOMPARE(settingsPage.first().first().toString(), QStringLiteral("transmissao"));
    }

    void languageChangeRenamesOnlyTheTrainingPreset()
    {
        tour->start();
        current.name = QStringLiteral("outro idioma");
        session->retranslate();
        QCOMPARE(current.name, trainingProjectName());
        tour->leave();
        const QString name = current.name;
        session->retranslate();
        QCOMPARE(current.name, name);
    }

    void restartingBeginsFromScratch()
    {
        walkTo(TourSteps::CameraToPreview);
        tour->leave();
        QVERIFY(tour->start());
        tour->next();
        QCOMPARE(tour->step(), int(TourSteps::AddCamera)); // o preset de treino é novo e vazio
        QVERIFY(!tour->actionDone());
    }

    void showStepIgnoresInvalidSteps()
    {
        tour->start();
        tour->showStep(TourSteps::TitleOverlay);
        QCOMPARE(tour->step(), int(TourSteps::TitleOverlay));
        tour->showStep(-1);
        tour->showStep(TourSteps::Count);
        QCOMPARE(tour->step(), int(TourSteps::TitleOverlay));
    }

    // Capturas (--open=tour:<passo>): o passo aparece com as ações de antes feitas e a dele não.
    void showStepWithRehearsalPlaysOnlyTheEarlierActions()
    {
        InputsController library(engine, inputs, switcher, overlays);
        TourRehearsal rehearsal({&library, switcher, overlays});
        tour->setRehearsal(&rehearsal);
        tour->start();
        tour->showStep(TourSteps::TitleOverlay);
        QCOMPARE(tour->step(), int(TourSteps::TitleOverlay));
        QCOMPARE(inputs->countOfKind(InputKind::Camera), 1);
        QCOMPARE(inputs->countOfKind(InputKind::Title), 1);
        QCOMPARE(inputs->find(switcher->programId())->kind, InputKind::Camera);
        QCOMPARE(overlays->channels()[0], NoInput);
        QVERIFY(!tour->actionDone());
    }

    void showStepWithRehearsalLeavesTheStepsOwnActionUndone()
    {
        InputsController library(engine, inputs, switcher, overlays);
        TourRehearsal rehearsal({&library, switcher, overlays});
        tour->setRehearsal(&rehearsal);
        tour->start();
        tour->showStep(TourSteps::CameraToPreview);
        QCOMPARE(tour->step(), int(TourSteps::CameraToPreview));
        QCOMPARE(inputs->count(), 2);
        QCOMPARE(switcher->previewId(), NoInput);
        QVERIFY(!tour->actionDone());
    }
};

QTEST_GUILESS_MAIN(TestTourController)
#include "tst_tourcontroller.moc"

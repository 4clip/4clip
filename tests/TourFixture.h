#pragma once

#include "DemoProject.h"
#include "FakeEngine.h"
#include "InputsController.h"
#include "InputModel.h"
#include "OverlayController.h"
#include "PresetFiles.h"
#include "PresetsController.h"
#include "SwitcherController.h"
#include "TourCameras.h"
#include "TourController.h"
#include "TourProgress.h"
#include "TourRehearsal.h"
#include "TrainingMode.h"
#include "TrainingProject.h"
#include "TrainingSession.h"
#include "TransitionsController.h"

#include <QSettings>
#include <QTemporaryDir>

#include <memory>

namespace fourclip::test {

// Tour do primeiro evento montado com os controladores reais sobre o FakeEngine, com o projeto
// de demonstração aberto. Os testes do tour herdam dele: setUpTour() no init(), tearDownTour()
// no cleanup().
class TourFixture
{
protected:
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
    TourCameras *cameras = nullptr;
    TourProgress *progress = nullptr;
    TourController *tour = nullptr;
    // O que o motor responde a "há câmera ligada?" (TourCameras); o tour pergunta ao começar.
    bool cameraConnected = true;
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
                },
                {}};
    }

    QString savedPreset()
    {
        const QString file = dir->filePath(QStringLiteral("domingo.4clip"));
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

    // "Fazer por mim" e --open=tour: o TourRehearsal com os mesmos controladores da tela.
    std::unique_ptr<InputsController> library;
    std::unique_ptr<TourRehearsal> rehearsal;
    void attachRehearsal()
    {
        library = std::make_unique<InputsController>(engine, inputs, switcher, overlays);
        rehearsal = std::make_unique<TourRehearsal>(
            TourRehearsal::Parts{library.get(), switcher, overlays, inputs, cameras});
        tour->setRehearsal(rehearsal.get());
    }

    // Como o diálogo "Adicionar input" monta o rascunho no tour (precisa de attachRehearsal()).
    InputId addLikeTheDialog(InputKind::Value kind, const QVariantMap &filled)
    {
        QVariantMap draft = library->newDraft(kind);
        if (kind == InputKind::Camera)
            draft.insert(QStringLiteral("settings"), QVariantMap{{QStringLiteral("device"), QStringLiteral("default")}});
        for (auto field = filled.cbegin(); field != filled.cend(); ++field)
            draft.insert(field.key(), field.value());
        draft.insert(QStringLiteral("toPreview"), tour->newToPreview());
        return library->add(draft);
    }

    void setUpTour()
    {
        dir = std::make_unique<QTemporaryDir>();
        settings = std::make_unique<QSettings>(dir->filePath(QStringLiteral("settings.ini")), QSettings::IniFormat);
        engine = new FakeEngine(nullptr);
        inputs = new InputModel(nullptr);
        transitions = new TransitionsController(nullptr);
        switcher = new SwitcherController(engine, inputs, transitions, nullptr);
        overlays = new OverlayController(engine, inputs, nullptr);
        presets = new PresetsController(PresetHistory(settings.get()), hooks(), nullptr);
        mode = new TrainingMode(nullptr);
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
                                      nullptr);
        cameraConnected = true;
        cameras = new TourCameras([this] { return cameraConnected; }, nullptr);
        progress = new TourProgress({inputs, switcher, overlays, cameras}, nullptr);
        tour = new TourController({session, progress, cameras}, nullptr);
        QObject::connect(presets, &PresetsController::aboutToReplace, tour, &TourController::abandon);
        open(makeDemoProject());
    }

    void tearDownTour()
    {
        rehearsal.reset();
        library.reset();
        delete tour;
        delete progress;
        delete cameras;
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
};

} // namespace fourclip::test

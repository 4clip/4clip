#include "InputDraft.h"
#include "TourFixture.h"

#include <QSignalSpy>
#include <QTest>

using namespace fourclip;
using fourclip::test::TourFixture;

// A dica do tour dentro do diálogo "Adicionar input" (TourController::addInputHint), o tipo em que
// ele abre e a captura de tela no papel da câmera para quem não tem câmera ligada (TourCameras).
class TestTourDialogHint : public QObject, protected TourFixture
{
    Q_OBJECT

private slots:
    void init() { setUpTour(); }
    void cleanup() { tearDownTour(); }

    void addInputHintIsEmptyOutsideTheTour()
    {
        QCOMPARE(tour->addInputHint({}).hint, TourDialogGuide::NoHint);
    }

    void addInputHintIsEmptyInStepsWithoutDialog()
    {
        tour->start();
        QCOMPARE(tour->addInputHint({}).hint, TourDialogGuide::NoHint);
        walkTo(TourSteps::CameraToPreview);
        QCOMPARE(tour->addInputHint({}).hint, TourDialogGuide::NoHint);
    }

    void addInputHintFollowsTheCurrentStep()
    {
        walkTo(TourSteps::AddCamera);
        TourDialogGuide::Guide guide = tour->addInputHint({});
        QCOMPARE(guide.hint, TourDialogGuide::ChooseKind);
        QCOMPARE(guide.kind, InputKind::Camera);
        add(InputKind::Camera, QStringLiteral("Câmera 1"));
        guide = tour->addInputHint({});
        QCOMPARE(guide.hint, TourDialogGuide::ChooseKind);
        QCOMPARE(guide.kind, InputKind::Title);
    }

    // Sem câmera, o diálogo já abre na captura de tela, o mesmo tipo que a dica pede: o trilho não
    // destaca a câmera enquanto a dica aponta a tela.
    void withoutCameraTheDialogOpensOnTheScreen()
    {
        cameraConnected = false;
        walkTo(TourSteps::AddCamera);
        QVERIFY(tour->cameraMissing());
        QCOMPARE(tour->suggestedKind(), int(InputKind::Screen));
        Input camera;
        camera.name = QStringLiteral("Câmera 1");
        const TourDialogGuide::Guide guide = tour->addInputHint(InputDraft::fromInput(camera));
        QCOMPARE(guide.hint, TourDialogGuide::ChooseKind);
        QCOMPARE(guide.kind, InputKind::Screen);
    }

    // A câmera ligada depois do começo do tour vale ao abrir o diálogo de novo.
    void aCameraPluggedLaterCountsWhenTheDialogOpens()
    {
        cameraConnected = false;
        walkTo(TourSteps::AddCamera);
        QSignalSpy hint(tour, &TourController::draftHintChanged);
        QSignalSpy missing(tour, &TourController::cameraMissingChanged);
        cameraConnected = true;
        tour->refreshCameras();
        QCOMPARE(tour->suggestedKind(), int(InputKind::Camera));
        QVERIFY(!tour->cameraMissing());
        QCOMPARE(hint.count(), 1);
        QCOMPARE(missing.count(), 1);
    }

    // Fora do tour o diálogo não pergunta pelas câmeras (enumerar custa).
    void refreshCamerasDoesNothingOutsideTheTour()
    {
        cameraConnected = false;
        tour->refreshCameras();
        QVERIFY(!tour->cameraMissing());
    }

    // Sem câmera, a captura de tela faz o papel dela: adicionar, preview e program.
    void screenCaptureStandsInForTheCameraWithoutCamera()
    {
        cameraConnected = false;
        walkTo(TourSteps::AddCamera);
        const InputId screen = add(InputKind::Screen, QStringLiteral("Tela 1"));
        QCOMPARE(tour->step(), int(TourSteps::AddTitle));
        add(InputKind::Title, QStringLiteral("Pregador"));
        QCOMPARE(tour->step(), int(TourSteps::CameraToPreview));
        switcher->selectPreview(screen);
        QCOMPARE(tour->step(), int(TourSteps::CameraToProgram));
        switcher->cut();
        QCOMPARE(tour->step(), int(TourSteps::ProgramInfo));
    }

    // Com câmera ligada, uma captura de tela não cumpre os passos da câmera.
    void screenCaptureDoesNotCountWithACamera()
    {
        walkTo(TourSteps::AddCamera);
        const InputId screen = add(InputKind::Screen, QStringLiteral("Tela 1"));
        QCOMPARE(tour->step(), int(TourSteps::AddCamera));
        add(InputKind::Camera, QStringLiteral("Câmera 1"));
        add(InputKind::Title, QStringLiteral("Pregador"));
        QCOMPARE(tour->step(), int(TourSteps::CameraToPreview));
        switcher->selectPreview(screen);
        QCOMPARE(tour->step(), int(TourSteps::CameraToPreview));
    }

    void imageDoesNotStandInForTheCamera()
    {
        cameraConnected = false;
        walkTo(TourSteps::AddCamera);
        add(InputKind::Image, QStringLiteral("Logo"));
        QCOMPARE(tour->step(), int(TourSteps::AddCamera));
    }

    // "Fazer por mim" sem câmera adiciona a captura da primeira tela, não uma câmera preta.
    void doForMeAddsAScreenCaptureWithoutCamera()
    {
        cameraConnected = false;
        attachRehearsal();
        walkTo(TourSteps::AddCamera);
        tour->doForMe();
        QCOMPARE(inputs->countOfKind(InputKind::Screen), 1);
        QCOMPARE(inputs->countOfKind(InputKind::Camera), 0);
        QCOMPARE(tour->step(), int(TourSteps::AddTitle));
    }

    // "Fazer por mim" usa a captura de tela que o operador sem câmera adicionou.
    void doForMeUsesTheScreenCaptureWithoutCamera()
    {
        cameraConnected = false;
        attachRehearsal();
        walkTo(TourSteps::AddCamera);
        const InputId screen = add(InputKind::Screen, QStringLiteral("Tela 1"));
        add(InputKind::Title, QStringLiteral("Pregador"));
        QCOMPARE(tour->step(), int(TourSteps::CameraToPreview));
        tour->doForMe();
        QCOMPARE(switcher->previewId(), screen);
        QCOMPARE(inputs->countOfKind(InputKind::Camera), 0);
    }
};

QTEST_GUILESS_MAIN(TestTourDialogHint)
#include "tst_tourdialoghint.moc"

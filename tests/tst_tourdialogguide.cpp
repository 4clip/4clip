#include "InputDraft.h"
#include "TourDialogGuide.h"

#include <QTest>

using namespace fourclip;
using TourDialogGuide::Hint;

namespace {

constexpr TourSteps::Cameras WithCamera = TourSteps::Cameras::Connected;
constexpr TourSteps::Cameras WithoutCamera = TourSteps::Cameras::Missing;

QVariantMap draftOf(InputKind::Value kind, const QString &name)
{
    Input input;
    input.kind = kind;
    input.name = name;
    return InputDraft::fromInput(input);
}

QVariantMap cameraDraft(const QString &name)
{
    Input input;
    input.kind = InputKind::Camera;
    input.name = name;
    input.settings.insert(QStringLiteral("device"), QStringLiteral("x"));
    return InputDraft::fromInput(input);
}

QVariantMap titleDraft(const QString &title)
{
    Input input;
    input.kind = InputKind::Title;
    input.name = QStringLiteral("Título 1");
    input.slide.title = title;
    return InputDraft::fromInput(input);
}

QVariantMap screenDraft()
{
    Input input;
    input.kind = InputKind::Screen;
    input.name = QStringLiteral("Tela 1");
    input.settings.insert(QStringLiteral("display"), QStringLiteral("d"));
    return InputDraft::fromInput(input);
}

TourDialogGuide::Guide guideFor(TourSteps::Step step, const QVariantMap &draft,
                                TourSteps::Cameras cameras = WithCamera)
{
    return TourDialogGuide::forAddInput(step, draft, cameras);
}

} // namespace

// O que o diálogo "Adicionar input" destaca em cada passo do tour, na ordem do formulário: tipo,
// fonte, nome e "Adicionar input".
class TestTourDialogGuide : public QObject
{
    Q_OBJECT

private slots:
    void stepsWithoutDialogHaveNoHint()
    {
        for (TourSteps::Step step : {TourSteps::Intro, TourSteps::CameraToPreview, TourSteps::CameraToProgram,
                                     TourSteps::ProgramInfo, TourSteps::TitleOverlay, TourSteps::RecordAndStream,
                                     TourSteps::Finish})
            QCOMPARE(guideFor(step, cameraDraft(QStringLiteral("Câmera"))).hint, TourDialogGuide::NoHint);
    }

    void emptyDraftPointsToTheKind()
    {
        const auto guide = TourDialogGuide::forAddInput(TourSteps::AddCamera, {}, WithCamera);
        QCOMPARE(guide.hint, Hint::ChooseKind);
        QCOMPARE(guide.kind, InputKind::Camera);
    }

    void cameraStepWithAnotherKindPointsToTheCamera()
    {
        const auto guide = guideFor(TourSteps::AddCamera, titleDraft(QStringLiteral("Pr. João")));
        QCOMPARE(guide.hint, Hint::ChooseKind);
        QCOMPARE(guide.kind, InputKind::Camera);
    }

    void cameraWithoutDeviceAsksForTheDevice()
    {
        const auto draft = draftOf(InputKind::Camera, QStringLiteral("Câmera 1"));
        QCOMPARE(TourDialogGuide::forAddInput(TourSteps::AddCamera, draft, WithCamera).hint, Hint::FillSource);
    }

    void cameraWithDeviceAndNameAsksToConfirm()
    {
        const auto draft = cameraDraft(QStringLiteral("Câmera Púlpito"));
        QCOMPARE(TourDialogGuide::forAddInput(TourSteps::AddCamera, draft, WithCamera).hint, Hint::Confirm);
    }

    void emptyNameAsksForTheName()
    {
        const auto draft = cameraDraft(QString());
        QCOMPARE(TourDialogGuide::forAddInput(TourSteps::AddCamera, draft, WithCamera).hint, Hint::NameInput);
    }

    void titleWithoutTextAsksForTheText()
    {
        const auto draft = titleDraft(QString());
        QCOMPARE(TourDialogGuide::forAddInput(TourSteps::AddTitle, draft, WithCamera).hint, Hint::FillSource);
    }

    void titleWithTextAsksToConfirm()
    {
        const auto guide = guideFor(TourSteps::AddTitle, titleDraft(QStringLiteral("Pr. João")));
        QCOMPARE(guide.hint, Hint::Confirm);
        QCOMPARE(guide.kind, InputKind::Title);
    }

    void titleStepWithCameraDraftPointsToTheTitle()
    {
        const auto guide = guideFor(TourSteps::AddTitle, cameraDraft(QStringLiteral("Câmera")));
        QCOMPARE(guide.hint, Hint::ChooseKind);
        QCOMPARE(guide.kind, InputKind::Title);
    }

    // Sem câmera ligada, o passo da câmera pede a captura de tela.
    void withoutCameraTheCameraStepPointsToTheScreen()
    {
        const auto guide = guideFor(TourSteps::AddCamera, cameraDraft(QStringLiteral("Câmera")), WithoutCamera);
        QCOMPARE(guide.hint, Hint::ChooseKind);
        QCOMPARE(guide.kind, InputKind::Screen);
        QCOMPARE(TourDialogGuide::forAddInput(TourSteps::AddCamera, screenDraft(), WithoutCamera).hint, Hint::Confirm);
    }

    void invalidStepHasNoHint()
    {
        QCOMPARE(guideFor(TourSteps::Step(TourSteps::Count), {}).hint, TourDialogGuide::NoHint);
    }

    // O critério do que vale como câmera fica num lugar só (TourSteps), usado pelo diálogo, pelo
    // progresso e pelo "Fazer por mim".
    void screenStandsInForTheCameraOnlyWithoutCamera()
    {
        QVERIFY(TourSteps::countsAsCamera(InputKind::Camera, WithCamera));
        QVERIFY(!TourSteps::countsAsCamera(InputKind::Screen, WithCamera));
        QVERIFY(TourSteps::countsAsCamera(InputKind::Camera, WithoutCamera));
        QVERIFY(TourSteps::countsAsCamera(InputKind::Screen, WithoutCamera));
        QVERIFY(!TourSteps::countsAsCamera(InputKind::Image, WithoutCamera));
        QCOMPARE(TourSteps::cameraKind(WithCamera), InputKind::Camera);
        QCOMPARE(TourSteps::cameraKind(WithoutCamera), InputKind::Screen);
    }

    // O diálogo abre no mesmo tipo que a dica pede.
    void suggestedKindFollowsTheCameras()
    {
        QCOMPARE(TourSteps::suggestedKind(TourSteps::AddCamera, WithCamera), int(InputKind::Camera));
        QCOMPARE(TourSteps::suggestedKind(TourSteps::AddCamera, WithoutCamera), int(InputKind::Screen));
        QCOMPARE(TourSteps::suggestedKind(TourSteps::AddTitle, WithoutCamera), int(InputKind::Title));
        QCOMPARE(TourSteps::suggestedKind(TourSteps::Intro, WithoutCamera), TourSteps::NoSuggestedKind);
    }

    void withoutCameraTheTitleStepIsUnchanged()
    {
        const auto guide = TourDialogGuide::forAddInput(TourSteps::AddTitle, titleDraft(QString()), WithoutCamera);
        QCOMPARE(guide.hint, Hint::FillSource);
        QCOMPARE(guide.kind, InputKind::Title);
    }
};

QTEST_GUILESS_MAIN(TestTourDialogGuide)
#include "tst_tourdialogguide.moc"

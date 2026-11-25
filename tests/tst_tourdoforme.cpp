#include "TourFixture.h"

#include <QSignalSpy>
#include <QTest>

using namespace fourclip;
using fourclip::test::TourFixture;

// Tour do primeiro evento sem deixar o operador preso: o diálogo "Adicionar input" abre no tipo
// do passo (e, no do título, sem mandar o título ao preview), e "Fazer por mim" faz a ação do
// passo de verdade pelo TourRehearsal, até o fim do tour.
class TestTourDoForMe : public QObject, protected TourFixture
{
    Q_OBJECT

private slots:
    void init() { setUpTour(); }
    void cleanup() { tearDownTour(); }

    void titleStepPointsAtTheAddCard()
    {
        walkTo(TourSteps::AddTitle);
        QCOMPARE(tour->target(), QStringLiteral("addCard"));
    }

    void suggestedKindFollowsTheStep()
    {
        QCOMPARE(tour->suggestedKind(), TourSteps::NoSuggestedKind);
        QSignalSpy hint(tour, &TourController::draftHintChanged);
        tour->start();
        QCOMPARE(tour->suggestedKind(), TourSteps::NoSuggestedKind);
        QCOMPARE(hint.count(), 0); // nada mudou
        tour->next();
        QCOMPARE(tour->suggestedKind(), int(InputKind::Camera));
        add(InputKind::Camera, QStringLiteral("Câmera Púlpito"));
        QCOMPARE(tour->suggestedKind(), int(InputKind::Title));
        add(InputKind::Title, QStringLiteral("Pregador"));
        QCOMPARE(tour->step(), int(TourSteps::CameraToPreview));
        QCOMPARE(tour->suggestedKind(), TourSteps::NoSuggestedKind);
        QCOMPARE(hint.count(), 3);
        tour->back();
        tour->leave();
        QCOMPARE(tour->suggestedKind(), TourSteps::NoSuggestedKind);
    }

    void titleStepKeepsTheCameraInPreview()
    {
        QVERIFY(tour->newToPreview());
        walkTo(TourSteps::AddCamera);
        QVERIFY(tour->newToPreview());
        add(InputKind::Camera, QStringLiteral("Câmera Púlpito"));
        QCOMPARE(tour->step(), int(TourSteps::AddTitle));
        QVERIFY(!tour->newToPreview());
        add(InputKind::Title, QStringLiteral("Pregador"));
        QVERIFY(tour->newToPreview());
        tour->back();
        QVERIFY(!tour->newToPreview());
        tour->leave();
        QVERIFY(tour->newToPreview()); // uso normal inalterado
    }

    // Bug C6: o diálogo mandava o título ao preview; o tour já tinha pulado o passo 4 (a câmera
    // foi ao preview no passo 2), e o CUT do passo 5 punha o título no ar e prendia o operador.
    // Aqui, os dois inputs entram como o diálogo os monta (toPreview = newToPreview do passo).
    void titleAddedLikeTheDialogKeepsTheCameraForTheCut()
    {
        attachRehearsal();
        walkTo(TourSteps::AddCamera);
        const InputId camera = addLikeTheDialog(InputKind::Camera, {});
        QCOMPARE(switcher->previewId(), camera);
        QCOMPARE(tour->step(), int(TourSteps::AddTitle));
        addLikeTheDialog(InputKind::Title, {{QStringLiteral("slideTitle"), QStringLiteral("Pregador")}});
        QCOMPARE(switcher->previewId(), camera);
        QCOMPARE(tour->step(), int(TourSteps::CameraToProgram));
        switcher->cut();
        QCOMPARE(switcher->programId(), camera);
        QCOMPARE(tour->step(), int(TourSteps::ProgramInfo));
    }

    // "Fazer por mim" no passo da câmera não a manda ao preview (o passo 4 ensina o clique); o
    // título pelo diálogo também não: o tour para no passo 4, com o preview vazio.
    void doForMeCameraThenDialogTitleStopsAtCameraToPreview()
    {
        attachRehearsal();
        walkTo(TourSteps::AddCamera);
        tour->doForMe();
        QCOMPARE(tour->step(), int(TourSteps::AddTitle));
        QCOMPARE(switcher->previewId(), NoInput);
        addLikeTheDialog(InputKind::Title, {{QStringLiteral("slideTitle"), QStringLiteral("Pregador")}});
        QCOMPARE(switcher->previewId(), NoInput);
        QCOMPARE(tour->step(), int(TourSteps::CameraToPreview));
    }

    void doForMeAddsATitleAndAdvances()
    {
        attachRehearsal();
        walkTo(TourSteps::AddTitle);
        QVERIFY(tour->canDoForMe());
        tour->doForMe();
        QCOMPARE(inputs->countOfKind(InputKind::Title), 1);
        QCOMPARE(tour->step(), int(TourSteps::CameraToPreview));
    }

    void doForMeUsesTheOperatorsCamera()
    {
        attachRehearsal();
        const Made made = walkTo(TourSteps::CameraToPreview);
        tour->doForMe();
        QCOMPARE(switcher->previewId(), made.camera);
        QCOMPARE(tour->step(), int(TourSteps::CameraToProgram));
    }

    void doForMeOnProgramPutsTheCameraOnAir()
    {
        attachRehearsal();
        const Made made = walkTo(TourSteps::CameraToProgram);
        switcher->selectPreview(made.title);
        tour->doForMe();
        QCOMPARE(switcher->programId(), made.camera);
        QCOMPARE(tour->step(), int(TourSteps::ProgramInfo));
    }

    void doForMeOnTitleOverlayTurnsItOn()
    {
        attachRehearsal();
        const Made made = walkTo(TourSteps::TitleOverlay);
        tour->doForMe();
        QCOMPARE(overlays->channels()[0], made.title);
        QCOMPARE(tour->step(), int(TourSteps::RecordAndStream));
    }

    // O operador apagou a câmera depois de o tour pular o passo 4: o botão não pode ficar mudo.
    void doForMeOnProgramAddsTheCameraIfItWasRemoved()
    {
        attachRehearsal();
        const Made made = walkTo(TourSteps::CameraToProgram);
        library->remove(made.camera);
        QVERIFY(tour->canDoForMe());
        tour->doForMe();
        const InputId camera = inputs->firstOfKind(InputKind::Camera);
        QVERIFY(camera != NoInput);
        QCOMPARE(switcher->programId(), camera);
        QCOMPARE(tour->step(), int(TourSteps::ProgramInfo));
    }

    void doForMeOnTitleOverlayAddsTheTitleIfItWasRemoved()
    {
        attachRehearsal();
        const Made made = walkTo(TourSteps::TitleOverlay);
        library->remove(made.title);
        tour->doForMe();
        const InputId title = inputs->firstOfKind(InputKind::Title);
        QVERIFY(title != NoInput);
        QCOMPARE(overlays->channels()[0], title);
        QCOMPARE(tour->step(), int(TourSteps::RecordAndStream));
    }

    // T-bar parada no meio com o título entrando: o CUT completaria a troca e poria o título no
    // ar. O botão some até a transição acabar e volta depois.
    void doForMeWaitsForTheTransitionToEnd()
    {
        attachRehearsal();
        const Made made = walkTo(TourSteps::CameraToProgram);
        switcher->selectPreview(made.title);
        QSignalSpy changed(tour, &TourController::canDoForMeChanged);
        switcher->setTBar(0.5);
        QVERIFY(switcher->transitioning());
        QVERIFY(!tour->canDoForMe());
        QCOMPARE(changed.count(), 1);
        tour->doForMe();
        QVERIFY(switcher->transitioning());
        QVERIFY(switcher->programId() != made.title);
        switcher->setTBar(1.0); // o operador termina a troca: o título vai ao ar
        QVERIFY(!switcher->transitioning());
        QVERIFY(tour->canDoForMe());
        tour->doForMe();
        QCOMPARE(switcher->programId(), made.camera);
        QCOMPARE(tour->step(), int(TourSteps::ProgramInfo));
    }

    void canDoForMeFollowsTheRehearsal()
    {
        walkTo(TourSteps::AddTitle);
        QSignalSpy changed(tour, &TourController::canDoForMeChanged);
        attachRehearsal();
        QVERIFY(tour->canDoForMe());
        QCOMPARE(changed.count(), 1);
        rehearsal.reset();
        QVERIFY(!tour->canDoForMe());
        QCOMPARE(changed.count(), 2);
        tour->doForMe();
        QCOMPARE(tour->step(), int(TourSteps::AddTitle));
    }

    void doForMeIgnoresInfoAndDoneSteps()
    {
        attachRehearsal();
        tour->start();
        QVERIFY(!tour->canDoForMe());
        tour->doForMe();
        QCOMPARE(tour->step(), int(TourSteps::Intro));
        QCOMPARE(inputs->count(), 0);
        tour->next();
        add(InputKind::Camera, QStringLiteral("Câmera Púlpito"));
        tour->back(); // passo da câmera, já feito
        QCOMPARE(tour->step(), int(TourSteps::AddCamera));
        QVERIFY(!tour->canDoForMe());
        tour->doForMe();
        QCOMPARE(inputs->count(), 1);
        QCOMPARE(tour->step(), int(TourSteps::AddCamera));
    }

    void doForMeWithoutRehearsalDoesNothing()
    {
        walkTo(TourSteps::AddTitle);
        QVERIFY(!tour->canDoForMe());
        tour->doForMe();
        QCOMPARE(tour->step(), int(TourSteps::AddTitle));
        QCOMPARE(inputs->countOfKind(InputKind::Title), 0);
    }

    // Só com "Fazer por mim", do começo ao fim, e saindo sem travar.
    void doForMeWalksTheWholeTour()
    {
        attachRehearsal();
        tour->start();
        while (tour->step() < TourSteps::Finish) {
            const int before = tour->step();
            if (tour->canDoForMe())
                tour->doForMe();
            else
                tour->next();
            QVERIFY2(tour->step() > before, qPrintable(QStringLiteral("parou no passo %1").arg(before + 1)));
        }
        QCOMPARE(overlays->channels()[0], inputs->firstOfKind(InputKind::Title));
        QCOMPARE(switcher->programId(), inputs->firstOfKind(InputKind::Camera));
        tour->finish();
        QVERIFY(!tour->active());
        QVERIFY(!mode->active());
    }
};

QTEST_GUILESS_MAIN(TestTourDoForMe)
#include "tst_tourdoforme.moc"

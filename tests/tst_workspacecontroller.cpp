#include "ProjectSerializer.h"
#include "WorkspaceController.h"

#include <QSignalSpy>
#include <QTest>

using namespace fourclip;

// Divisões da janela principal: automático, limites do arraste e o preset.
class TestWorkspaceController : public QObject
{
    Q_OBJECT

private slots:
    void startsAutomatic()
    {
        WorkspaceController workspace;
        QVERIFY(workspace.topFraction() < 0);
        QVERIFY(workspace.mixerFraction() < 0);
        QCOMPARE(workspace.mixerWidth(1600, 300), 300.0);
    }

    // Tela grande como a do print: os monitores pela largura pediriam quase tudo.
    // A faixa da Playlist começa escondida, o botão do rodapé alterna e o preset guarda o modo.
    void playlistDockTogglesAndIsSaved()
    {
        WorkspaceController controller;
        QCOMPARE(controller.playlistDock(), QStringLiteral("hidden"));
        controller.togglePlaylistDock();
        QCOMPARE(controller.playlistDock(), QStringLiteral("open"));
        controller.setPlaylistDock(QStringLiteral("compact"));
        QCOMPARE(controller.playlistDock(), QStringLiteral("compact"));
        controller.togglePlaylistDock();
        QCOMPARE(controller.playlistDock(), QStringLiteral("hidden"));
        controller.setPlaylistDock(QStringLiteral("gigante"));
        QCOMPARE(controller.playlistDock(), QStringLiteral("hidden"));

        WorkspaceLayout layout;
        layout.playlistDock = WorkspaceLayout::PlaylistDock::Compact;
        QCOMPARE(WorkspaceLayout::fromMap(layout.toMap()), layout);
        QCOMPARE(WorkspaceLayout::fromMap({}).playlistDock, WorkspaceLayout::PlaylistDock::Hidden);
        controller.reset(layout);
        QCOMPARE(controller.playlistDock(), QStringLiteral("compact"));
    }

    void autoKeepsRoomForTheInputGrid()
    {
        WorkspaceController workspace;
        const double total = 780;
        const double top = workspace.topHeight(total, 650);
        QVERIFY(total - top >= WorkspaceLayout::AutoMinGridPixels);
        QVERIFY(total - top >= total * WorkspaceLayout::AutoMinGridFraction - 0.001);
    }

    // Notebook de 1366 × 768: a área entre o topo e o rodapé tem ~460 px. A grade fica com o
    // mínimo dela e o resto vai para os monitores (antes, 260 px de grade deixavam ~200 para eles).
    void autoOnASmallScreenGivesTheRestToTheMonitors()
    {
        WorkspaceController workspace;
        QCOMPARE(workspace.topHeight(460, 340), 460 - WorkspaceLayout::AutoMinGridPixels);
        QCOMPARE(WorkspaceLayout::AutoMinGridPixels, 200.0);
    }

    void autoUsesWhatTheMonitorsWantWhenItFits()
    {
        WorkspaceController workspace;
        QCOMPARE(workspace.topHeight(1000, 450), 450.0);
    }

    void autoNeverShrinksBelowTheMinimum()
    {
        WorkspaceController workspace;
        QCOMPARE(workspace.topHeight(1000, 50), 1000 * WorkspaceLayout::MinTopFraction);
    }

    void draggedFractionsStayInsideLimits()
    {
        WorkspaceController workspace;
        workspace.setTopFraction(0.95);
        QCOMPARE(workspace.topFraction(), WorkspaceLayout::MaxTopFraction);
        workspace.setTopFraction(0.05);
        QCOMPARE(workspace.topFraction(), WorkspaceLayout::MinTopFraction);
        workspace.setMixerFraction(0.9);
        QCOMPARE(workspace.mixerFraction(), WorkspaceLayout::MaxMixerFraction);
        QCOMPARE(workspace.topHeight(1000, 450), 1000 * WorkspaceLayout::MinTopFraction);
    }

    void doubleClickBackToAutomatic()
    {
        WorkspaceController workspace;
        workspace.setTopFraction(0.5);
        workspace.resetTop();
        QVERIFY(workspace.topFraction() < 0);
    }

    void notifiesOnlyOnChange()
    {
        WorkspaceController workspace;
        QSignalSpy changed(&workspace, &WorkspaceController::changed);
        workspace.setTopFraction(0.5);
        workspace.setTopFraction(0.5);
        workspace.resetMixer(); // já automático
        QCOMPARE(changed.count(), 1);
    }

    // Bug: um clique na divisão, sem arrastar, trocava o automático por um tamanho fixo.
    void clickWithoutDragKeepsAutomatic()
    {
        WorkspaceController workspace;
        workspace.topReleased(400, 400.5, 1000, 1000, 400);
        QVERIFY(workspace.topFraction() < 0);
        workspace.mixerReleased(300, 300, 1600, 5000, 400);
        QVERIFY(workspace.mixerFraction() < 0);
    }

    void dragSavesTheFraction()
    {
        WorkspaceController workspace;
        workspace.topReleased(400, 500, 1000, 1000, 400);
        QCOMPARE(workspace.topFraction(), 0.5);
    }

    // Bug: o duplo clique na divisão nunca voltava ao automático.
    void doubleClickWithoutDragGoesBackToAutomatic()
    {
        WorkspaceController workspace;
        workspace.setTopFraction(0.6);
        workspace.topReleased(600, 600, 1000, 1000, 400);
        QCOMPARE(workspace.topFraction(), 0.6); // primeiro clique: nada
        workspace.topReleased(600, 600, 1000, 1300, 400);
        QVERIFY(workspace.topFraction() < 0);
    }

    void slowClicksAreNotADoubleClick()
    {
        WorkspaceController workspace;
        workspace.setMixerFraction(0.2);
        workspace.mixerReleased(320, 320, 1600, 1000, 400);
        workspace.mixerReleased(320, 320, 1600, 2000, 400);
        QCOMPARE(workspace.mixerFraction(), 0.2);
    }

    void dragBetweenClicksResetsTheDoubleClick()
    {
        WorkspaceController workspace;
        workspace.topReleased(400, 400, 1000, 1000, 400);
        workspace.topReleased(400, 520, 1000, 1100, 400); // arrastou
        workspace.topReleased(520, 520, 1000, 1200, 400); // um clique só
        QCOMPARE(workspace.topFraction(), 0.52);
    }

    void layoutSurvivesThePreset()
    {
        Project project;
        project.layout = {0.42, 0.2};
        Project back;
        QString error;
        QVERIFY(ProjectSerializer::fromJson(ProjectSerializer::toJson(project), &back, &error));
        QCOMPARE(back.layout, project.layout);
    }

    void oldPresetOrBadValuesOpenAutomatic()
    {
        Project back;
        QString error;
        QVERIFY(ProjectSerializer::fromJson(R"({"4clip": 1})", &back, &error));
        QVERIFY(back.layout.topFraction < 0);
        QVERIFY(ProjectSerializer::fromJson(R"({"4clip": 1, "layout": {"topFraction": 7}})", &back, &error));
        QCOMPARE(back.layout.topFraction, WorkspaceLayout::MaxTopFraction);
    }
};

QTEST_GUILESS_MAIN(TestWorkspaceController)
#include "tst_workspacecontroller.moc"

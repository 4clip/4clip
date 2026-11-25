#include "BrowserInteractionController.h"
#include "BrowserSource.h"
#include "DraftPreviewController.h"
#include "FakeEngine.h"
#include "InputModel.h"
#include "InputsController.h"
#include "OverlayController.h"
#include "PageInput.h"
#include "PageInputArea.h"
#include "SwitcherController.h"
#include "TransitionsController.h"

#include <QKeyEvent>
#include <QMouseEvent>
#include <QSignalSpy>
#include <QTest>
#include <QWheelEvent>

using namespace fourclip;
using fourclip::test::FakeEngine;
using PageEvent = FakeEngine::PageEvent;

// "Permitir interação" do input Navegador: a opção no preset (sem recriar a página), a posição
// na prévia em fração do quadro, o código das teclas, as regras do BrowserInteractionController
// (quando aceita, o modo Interagir, a prévia do rascunho) e o PageInputArea, com o FakeEngine.
class TestBrowserInteraction : public QObject
{
    Q_OBJECT

private:
    FakeEngine *engine = nullptr;
    InputModel *inputs = nullptr;
    TransitionsController *transitions = nullptr;
    SwitcherController *switcher = nullptr;
    OverlayController *overlays = nullptr;
    InputsController *library = nullptr;
    DraftPreviewController *draft = nullptr;
    BrowserInteractionController *interaction = nullptr;

    QVariantMap browserDraft(bool interact, const QString &url = QStringLiteral("https://igreja.example/placar")) const
    {
        BrowserSource page;
        page.url = url;
        page.interact = interact;
        QVariantMap result = library->newDraft(InputKind::Browser);
        result.insert(QStringLiteral("settings"), page.toSettings());
        result.insert(QStringLiteral("name"), QStringLiteral("Placar"));
        return result;
    }

    int addBrowser(bool interact) { return library->add(browserDraft(interact)); }

    void setInteract(int inputId, bool interact)
    {
        QVariantMap edited = library->draftFor(inputId);
        QVariantMap settings = edited.value(QStringLiteral("settings")).toMap();
        settings.insert(QStringLiteral("interact"), interact);
        edited.insert(QStringLiteral("settings"), settings);
        QVERIFY(library->update(inputId, edited));
    }

    static PagePointer at(double x, double y) { return {QPointF(x, y), Qt::NoModifier, Qt::NoButton}; }

    static DisplayTarget inputPage(int inputId) { return {DisplayTarget::Kind::Input, inputId}; }

private slots:
    void init()
    {
        engine = new FakeEngine(this);
        engine->webPagesSupported = true;
        engine->draftPreview = true;
        inputs = new InputModel(this);
        transitions = new TransitionsController(this);
        switcher = new SwitcherController(engine, inputs, transitions, this);
        overlays = new OverlayController(engine, inputs, this);
        library = new InputsController(engine, inputs, switcher, overlays, this);
        draft = new DraftPreviewController(engine, inputs, this, 0);
        interaction = new BrowserInteractionController(engine, inputs, draft, this);
    }

    void cleanup()
    {
        for (QObject *each : std::initializer_list<QObject *>{interaction, draft, library, overlays, switcher,
                                                               transitions, inputs, engine})
            delete each;
    }

    void interactIsOffByDefaultAndKeptInThePreset()
    {
        QVERIFY(!BrowserSource::fromSettings({}).interact);
        BrowserSource page;
        page.interact = true;
        QVERIFY(BrowserSource::fromSettings(page.toSettings()).interact);
        QVERIFY(!BrowserSource::engineSettings(page.toSettings()).contains(QStringLiteral("interact")));
    }

    // Ligar ou desligar a interação não recria a página no ar (nem a da prévia).
    void togglingInteractKeepsThePage()
    {
        const int page = addBrowser(false);
        setInteract(page, true);
        QVERIFY(engine->updatedInputs.isEmpty());
        QVERIFY(BrowserSource::fromSettings(inputs->find(page)->settings).interact);

        draft->show(browserDraft(false));
        QTRY_COMPARE(engine->draftPreviews.size(), 1);
        draft->show(browserDraft(true));
        QTest::qWait(20);
        QCOMPARE(engine->draftPreviews.size(), 1);
        QCOMPARE(draft->status(), DraftPreviewController::Showing);
    }

    void framePointFollowsTheLetterbox()
    {
        const double wide = 16.0 / 9.0;
        QCOMPARE(PageInput::framePoint({160, 90}, {320, 180}, wide).value(), QPointF(0.5, 0.5));
        // Item mais largo: faixas dos lados (quadro de 320 px no meio de 480).
        QCOMPARE(PageInput::framePoint({80, 0}, {480, 180}, wide).value(), QPointF(0.0, 0.0));
        QCOMPARE(PageInput::framePoint({400, 180}, {480, 180}, wide).value(), QPointF(1.0, 1.0));
        QCOMPARE(PageInput::framePoint({40, 90}, {480, 180}, wide).value(), QPointF(-0.125, 0.5)); // faixa
        QVERIFY(!PageInput::insideFrame(QPointF(-0.125, 0.5)));
        QVERIFY(PageInput::insideFrame(QPointF(1.0, 0.0)));
        QCOMPARE(PageInput::clampToFrame(QPointF(-0.125, 1.5)), QPointF(0.0, 1.0));
        // Item mais alto: faixas em cima e embaixo.
        QCOMPARE(PageInput::framePoint({160, 160}, {320, 320}, wide).value(), QPointF(0.5, 0.5));
        QVERIFY(!PageInput::insideFrame(PageInput::framePoint({160, 20}, {320, 320}, wide).value()));
        QVERIFY(!PageInput::framePoint({1, 1}, {0, 0}, wide));
    }

    void keyCodesFollowThePage()
    {
        QCOMPARE(PageInput::domKeyCode(Qt::Key_A), 0x41);
        QCOMPARE(PageInput::domKeyCode(Qt::Key_5), 0x35);
        QCOMPARE(PageInput::domKeyCode(Qt::Key_Left), 0x25);
        QCOMPARE(PageInput::domKeyCode(Qt::Key_Return), 0x0D);
        QCOMPARE(PageInput::domKeyCode(Qt::Key_Backspace), 0x08);
        QCOMPARE(PageInput::domKeyCode(Qt::Key_F5), 0x74);
        QCOMPARE(PageInput::domKeyCode(Qt::Key_VolumeUp), 0);
    }

    void onlyBrowserInputsWithTheOptionAccept()
    {
        const int off = addBrowser(false);
        const int on = addBrowser(true);
        const int camera = library->add({{QStringLiteral("kind"), int(InputKind::Camera)},
                                         {QStringLiteral("name"), QStringLiteral("Câmera")},
                                         {QStringLiteral("settings"),
                                          QVariantMap{{QStringLiteral("device"), QStringLiteral("cam-1")}}}});
        QVERIFY(interaction->canInteract(on));
        QVERIFY(!interaction->canInteract(off));
        QVERIFY(!interaction->canInteract(camera));
        QVERIFY(!interaction->canInteract(999));

        QSignalSpy changed(interaction, &BrowserInteractionController::inputChanged);
        QVERIFY(!interaction->begin(off));
        QCOMPARE(interaction->input(), NoInput);
        QCOMPARE(changed.count(), 0);

        engine->webPagesSupported = false; // motor sem páginas (simulado)
        QVERIFY(!interaction->available());
        QVERIFY(!interaction->begin(on));
    }

    void interactModeSendsEventsToTheInput()
    {
        const int page = addBrowser(true);
        QSignalSpy changed(interaction, &BrowserInteractionController::inputChanged);
        QVERIFY(interaction->begin(page));
        QVERIFY(interaction->begin(page)); // de novo: nada muda
        QCOMPARE(changed.count(), 1);
        QCOMPARE(interaction->input(), page);
        QCOMPARE(interaction->inputName(), QStringLiteral("Placar"));

        interaction->focus(VideoTarget::Input, true);
        interaction->move(VideoTarget::Input, at(0.25, 0.5));
        interaction->click(VideoTarget::Input, at(0.25, 0.5), {Qt::LeftButton, false, 1});
        interaction->wheel(VideoTarget::Input, at(0.25, 0.5), {0, -120});
        interaction->key(VideoTarget::Input, {Qt::Key_A, 0, QStringLiteral("a"), Qt::NoModifier, false});

        QCOMPARE(engine->pageEvents.size(), 5);
        for (const PageEvent &event : std::as_const(engine->pageEvents))
            QCOMPARE(event.page, inputPage(page));
        QCOMPARE(engine->pageEvents.at(0).type, PageEvent::Focus);
        QVERIFY(engine->pageEvents.at(0).focused);
        QCOMPARE(engine->pageEvents.at(1).pointer.position, QPointF(0.25, 0.5));
        QCOMPARE(engine->pageEvents.at(2).click.button, Qt::LeftButton);
        QCOMPARE(engine->pageEvents.at(3).wheel, QPoint(0, -120));
        QCOMPARE(engine->pageEvents.at(4).key.text, QStringLiteral("a"));
    }

    void invalidEventsAreIgnored()
    {
        const int page = addBrowser(true);
        interaction->click(VideoTarget::Input, at(0.5, 0.5), {}); // fora do modo Interagir
        QVERIFY(interaction->begin(page));
        interaction->click(VideoTarget::Input, at(1.5, 0.5), {});           // fora do quadro
        interaction->click(VideoTarget::Input, at(0.5, 0.5), {Qt::BackButton, false, 1}); // lateral
        interaction->click(VideoTarget::Input, at(0.5, 0.5), {Qt::LeftButton, false, 0});
        interaction->wheel(VideoTarget::Input, at(0.5, 0.5), {});
        interaction->move(VideoTarget::Program, at(0.5, 0.5));
        interaction->key(VideoTarget::Draft, {}); // prévia sem rascunho
        QVERIFY(engine->pageEvents.isEmpty());
    }

    // Bug: soltar o botão fora do quadro era descartado e o botão ficava preso na página (o
    // arrasto e a seleção seguiam o mouse).
    void releaseAndDragOutsideTheFrameReachThePage()
    {
        const int page = addBrowser(true);
        QVERIFY(interaction->begin(page));
        interaction->click(VideoTarget::Input, at(0.5, 0.5), {Qt::LeftButton, false, 1});
        const PagePointer dragging{QPointF(1.5, -0.25), Qt::NoModifier, Qt::LeftButton};
        interaction->move(VideoTarget::Input, dragging);
        interaction->click(VideoTarget::Input, at(1.5, 0.5), {Qt::LeftButton, true, 1});
        interaction->move(VideoTarget::Input, at(1.5, 0.5)); // sem botão: o mouse sai

        QCOMPARE(engine->pageEvents.size(), 4);
        QCOMPARE(engine->pageEvents.at(1).type, PageEvent::Move);
        QCOMPARE(engine->pageEvents.at(1).pointer.position, QPointF(1.0, 0.0));
        QCOMPARE(engine->pageEvents.at(2).type, PageEvent::Click);
        QVERIFY(engine->pageEvents.at(2).click.released);
        QCOMPARE(engine->pageEvents.at(2).pointer.position, QPointF(1.0, 0.5));
        QCOMPARE(engine->pageEvents.at(3).type, PageEvent::Leave);
    }

    // Bug: outro preset com um input Navegador de mesmo id mantinha o modo Interagir, agora
    // mandando cliques e teclas para a página de outro evento.
    void openingAnotherPresetEndsTheMode()
    {
        const int page = addBrowser(true);
        QVERIFY(interaction->begin(page));
        const QList<Input> sameIds = inputs->inputs();
        inputs->setInputs(sameIds);
        QCOMPARE(interaction->input(), NoInput);
    }

    void endingReleasesThePage()
    {
        const int page = addBrowser(true);
        QVERIFY(interaction->begin(page));
        QSignalSpy changed(interaction, &BrowserInteractionController::inputChanged);
        interaction->end();
        interaction->end();
        QCOMPARE(changed.count(), 1);
        QCOMPARE(interaction->input(), NoInput);
        QCOMPARE(engine->pageEvents.size(), 2);
        QCOMPARE(engine->pageEvents.at(0).type, PageEvent::Leave);
        QCOMPARE(engine->pageEvents.at(1).type, PageEvent::Focus);
        QVERIFY(!engine->pageEvents.at(1).focused);
        QCOMPARE(engine->pageEvents.at(1).page, inputPage(page));
    }

    void modeEndsWhenTheOptionIsTurnedOffOrTheInputGoes()
    {
        const int page = addBrowser(true);
        QVERIFY(interaction->begin(page));
        QSignalSpy changed(interaction, &BrowserInteractionController::inputChanged);
        setInteract(page, false);
        QCOMPARE(interaction->input(), NoInput);
        QCOMPARE(changed.count(), 1);

        setInteract(page, true);
        QVERIFY(interaction->begin(page));
        library->remove(page);
        QCOMPARE(interaction->input(), NoInput);
    }

    void renamingFollowsTheTitle()
    {
        const int page = addBrowser(true);
        QVERIFY(interaction->begin(page));
        QSignalSpy changed(interaction, &BrowserInteractionController::inputChanged);
        QVariantMap edited = library->draftFor(page);
        edited.insert(QStringLiteral("name"), QStringLiteral("Contagem"));
        QVERIFY(library->update(page, edited));
        QCOMPARE(interaction->inputName(), QStringLiteral("Contagem"));
        QCOMPARE(changed.count(), 1);
        QCOMPARE(interaction->input(), page);
    }

    void draftAcceptsOnlyWhileShowingWithTheOption()
    {
        QSignalSpy changed(interaction, &BrowserInteractionController::draftInteractiveChanged);
        draft->show(browserDraft(true));
        QTRY_VERIFY(interaction->draftInteractive());
        QCOMPARE(changed.count(), 1);

        interaction->click(VideoTarget::Draft, at(0.5, 0.5), {Qt::LeftButton, false, 1});
        QCOMPARE(engine->pageEvents.size(), 1);
        QCOMPARE(engine->pageEvents.first().page.kind, DisplayTarget::Kind::Draft);

        // Opção desligada no diálogo (bug: a página continuava com o foco e o mouse).
        draft->show(browserDraft(false));
        QVERIFY(!interaction->draftInteractive());
        QCOMPARE(engine->pageEvents.size(), 3);
        QCOMPARE(engine->pageEvents.at(1).type, PageEvent::Leave);
        QCOMPARE(engine->pageEvents.at(1).page.kind, DisplayTarget::Kind::Draft);
        QCOMPARE(engine->pageEvents.at(2).type, PageEvent::Focus);
        QVERIFY(!engine->pageEvents.at(2).focused);
        engine->pageEvents.clear();
        draft->show(browserDraft(true));
        QVERIFY(interaction->draftInteractive());
        draft->show(browserDraft(true, QStringLiteral("https://igreja.example/outra"))); // esperando a prévia nova
        QVERIFY(!interaction->draftInteractive());
        QTRY_VERIFY(interaction->draftInteractive());
        draft->clear();
        QVERIFY(!interaction->draftInteractive());
        const qsizetype released = engine->pageEvents.size();
        interaction->click(VideoTarget::Draft, at(0.5, 0.5), {Qt::LeftButton, false, 1});
        QCOMPARE(engine->pageEvents.size(), released);
    }

    // O item leva o ponto em fração do quadro; fica com as teclas (atalhos fixos não as pegam);
    // Esc não vai para a página e não sobe para o diálogo.
    void areaMapsEventsAndLeavesEscapeOut()
    {
        draft->show(browserDraft(true));
        QTRY_VERIFY(interaction->draftInteractive());
        PageInputArea area;
        area.setSize({480, 180});
        area.setController(interaction);
        area.setSurface(VideoTarget::Draft);
        QSignalSpy exit(&area, &PageInputArea::exitRequested);

        QMouseEvent press(QEvent::MouseButtonPress, QPointF(240, 90), QPointF(240, 90), Qt::LeftButton, Qt::LeftButton,
                          Qt::NoModifier);
        QCoreApplication::sendEvent(&area, &press);
        QMouseEvent outside(QEvent::MouseButtonPress, QPointF(20, 90), QPointF(20, 90), Qt::LeftButton, Qt::LeftButton,
                            Qt::NoModifier);
        QCoreApplication::sendEvent(&area, &outside); // na faixa do lado: nada
        QWheelEvent wheel(QPointF(240, 90), QPointF(240, 90), {}, {0, 120}, Qt::NoButton, Qt::NoModifier,
                          Qt::NoScrollPhase, false);
        QCoreApplication::sendEvent(&area, &wheel);
        QKeyEvent override(QEvent::ShortcutOverride, Qt::Key_Escape, Qt::NoModifier);
        override.ignore();
        QCoreApplication::sendEvent(&area, &override);
        QVERIFY(override.isAccepted());
        QKeyEvent escape(QEvent::KeyPress, Qt::Key_Escape, Qt::NoModifier);
        QCoreApplication::sendEvent(&area, &escape);
        QVERIFY(escape.isAccepted());
        QKeyEvent letter(QEvent::KeyPress, Qt::Key_B, Qt::ShiftModifier, QStringLiteral("B"));
        QCoreApplication::sendEvent(&area, &letter);

        QCOMPARE(exit.count(), 1);
        QCOMPARE(engine->pageEvents.size(), 3);
        QCOMPARE(engine->pageEvents.at(0).type, PageEvent::Click);
        QCOMPARE(engine->pageEvents.at(0).pointer.position, QPointF(0.5, 0.5));
        QCOMPARE(engine->pageEvents.at(1).wheel, QPoint(0, 120));
        QCOMPARE(engine->pageEvents.at(2).key.key, int(Qt::Key_B));
        QCOMPARE(engine->pageEvents.at(2).key.modifiers, Qt::ShiftModifier);
    }
};

QTEST_MAIN(TestBrowserInteraction)
#include "tst_browserinteraction.moc"

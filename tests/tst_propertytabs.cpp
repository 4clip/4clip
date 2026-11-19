#include "DemoProject.h"
#include "FakeEngine.h"
#include "InputDraft.h"
#include "InputModel.h"
#include "InputsController.h"
#include "OverlayController.h"
#include "SwitcherController.h"

#include <QTest>

using namespace take;
using take::test::FakeEngine;

// Abas do painel de propriedades: rascunho de ida e volta e o que o controlador manda
// ao motor quando só uma aba muda.
class TestPropertyTabs : public QObject
{
    Q_OBJECT

private:
    FakeEngine *engine = nullptr;
    InputModel *inputs = nullptr;
    SwitcherController *switcher = nullptr;
    OverlayController *overlays = nullptr;
    InputsController *library = nullptr;

    static Input inputWithAllTabs()
    {
        Input input;
        input.id = 3;
        input.name = QStringLiteral("Câmera");
        input.image.brightness = 0.25;
        input.image.chroma = {true, QColor(0x00, 0x00, 0xFF), 40, 12};
        input.placement = {0.5, -0.5, 0.25, 15.0, {10, 20, 30, 40}};
        input.audio = {6.0, 120, true, false};
        input.layers = {{9, {0.3, 0.62, 0.62, 0.0, {}}}};
        input.triggers = {{Trigger::When::OnAir, Trigger::Action::OverlayIn, 1, 9, {}, {}},
                          {Trigger::When::OffAir, Trigger::Action::StopRecording, 0, NoInput, {}, {}}};
        return input;
    }

private slots:
    void init()
    {
        engine = new FakeEngine(this);
        inputs = new InputModel(this);
        inputs->setInputs(makeDemoProject().inputs);
        switcher = new SwitcherController(engine, inputs, new TransitionsController(this), this);
        overlays = new OverlayController(engine, inputs, this);
        library = new InputsController(engine, inputs, switcher, overlays, this);
    }

    void cleanup()
    {
        delete library;
        delete overlays;
        delete switcher;
        delete inputs;
        delete engine;
    }

    void draftRoundTripKeepsEveryTab()
    {
        const Input original = inputWithAllTabs();
        const Input back = InputDraft::toInput(InputDraft::fromInput(original), original.id);

        QCOMPARE(back.image, original.image);
        QCOMPARE(back.placement, original.placement);
        QCOMPARE(back.audio, original.audio);
        QCOMPARE(back.layers, original.layers);
        QCOMPARE(back.triggers, original.triggers);
    }

    void missingTabsGetNeutralDefaults()
    {
        const Input input = InputDraft::toInput({{QStringLiteral("name"), QStringLiteral("X")}}, 1);

        QVERIFY(input.image.isNeutralColor());
        QVERIFY(!input.image.chroma.enabled);
        QVERIFY(input.placement.isIdentity());
        QCOMPARE(input.audio, InputAudio());
        QVERIFY(input.layers.isEmpty());
        QVERIFY(input.triggers.isEmpty());
    }

    void unknownTriggerNamesAreIgnored()
    {
        const QVariantList list{QVariantMap{{QStringLiteral("when"), QStringLiteral("someday")},
                                            {QStringLiteral("action"), QStringLiteral("overlayIn")}}};
        QVERIFY(Trigger::fromList(list).isEmpty());
    }

    void changingOnlyATabDoesNotRecreateTheSource()
    {
        QVariantMap draft = library->draftFor(1);
        QVariantMap image = draft.value(QStringLiteral("image")).toMap();
        image.insert(QStringLiteral("brightness"), 0.4);
        draft.insert(QStringLiteral("image"), image);

        QVERIFY(library->update(1, draft));

        QVERIFY(engine->updatedInputs.isEmpty());
        QCOMPARE(engine->imageCalls.size(), 1);
        QCOMPARE(engine->imageCalls.first().first, 1);
        QCOMPARE(engine->imageCalls.first().second.brightness, 0.4);
        QVERIFY(engine->placementCalls.isEmpty());
        QVERIFY(engine->audioCalls.isEmpty());
        QVERIFY(engine->layerCalls.isEmpty());
    }

    void eachTabGoesToItsOwnCommand()
    {
        Input input = *inputs->find(1);
        input.placement.zoom = 0.5;
        input.audio.gainDb = -3.0;
        input.layers = {{9, {}}};
        QVERIFY(library->update(1, InputDraft::fromInput(input)));

        QCOMPARE(engine->placementCalls.size(), 1);
        QCOMPARE(engine->audioCalls.size(), 1);
        QCOMPARE(engine->layerCalls.size(), 1);
        QVERIFY(engine->imageCalls.isEmpty());
        QVERIFY(engine->updatedInputs.isEmpty());
    }

    void removingAnInputDropsLayersAndTriggersThatUseIt()
    {
        Input host = *inputs->find(1);
        host.layers = {{9, {}}, {5, {}}};
        host.triggers = {{Trigger::When::OnAir, Trigger::Action::OverlayIn, 0, 9, {}, {}},
                         {Trigger::When::OffAir, Trigger::Action::OverlayOut, 0, NoInput, {}, {}}};
        QVERIFY(library->update(1, InputDraft::fromInput(host)));
        engine->layerCalls.clear();

        library->remove(9);

        const Input *after = inputs->find(1);
        QCOMPARE(after->layers.size(), 1);
        QCOMPARE(after->layers.first().input, 5);
        QCOMPARE(after->triggers.size(), 1);
        QCOMPARE(after->triggers.first().action, Trigger::Action::OverlayOut);
        QCOMPARE(engine->layerCalls.size(), 1);
        QCOMPARE(engine->layerCalls.first().first, 1);
    }
};

QTEST_GUILESS_MAIN(TestPropertyTabs)
#include "tst_propertytabs.moc"

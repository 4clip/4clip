#include "DemoProject.h"
#include "FakeEngine.h"
#include "InputModel.h"
#include "OverlayController.h"

#include <QSignalSpy>
#include <QTest>

using namespace fourclip;
using fourclip::test::FakeEngine;

class TestOverlayController : public QObject
{
    Q_OBJECT

private:
    FakeEngine *engine = nullptr;
    InputModel *inputs = nullptr;
    OverlayController *overlays = nullptr;

private slots:
    void init()
    {
        engine = new FakeEngine(this);
        inputs = new InputModel(this);
        inputs->setInputs(makeDemoProject().inputs);
        overlays = new OverlayController(engine, inputs, this);
    }

    void cleanup()
    {
        delete overlays;
        delete inputs;
        delete engine;
    }

    void startsEmpty()
    {
        for (InputId input : overlays->channels())
            QCOMPARE(input, NoInput);
    }

    void toggleTurnsOnAndOff()
    {
        QSignalSpy spy(overlays, &OverlayController::channelsChanged);

        overlays->toggle(0, 5);
        QCOMPARE(overlays->channels()[0], 5);
        QCOMPARE(engine->overlayCalls.constLast(), qMakePair(0, 5));

        overlays->toggle(0, 5);
        QCOMPARE(overlays->channels()[0], NoInput);
        QCOMPARE(engine->overlayCalls.constLast(), qMakePair(0, NoInput));
        QCOMPARE(spy.count(), 2);
    }

    void toggleReplacesOtherInputOnSameChannel()
    {
        overlays->toggle(1, 5);
        overlays->toggle(1, 9);
        QCOMPARE(overlays->channels()[1], 9);
    }

    void invalidChannelOrInputIsIgnored()
    {
        overlays->toggle(-1, 5);
        overlays->toggle(OverlayChannelCount, 5);
        overlays->toggle(0, 999);
        QVERIFY(engine->overlayCalls.isEmpty());
    }

    void clearOnlyNotifiesWhenSomethingChanges()
    {
        QSignalSpy spy(overlays, &OverlayController::channelsChanged);
        overlays->clear(2);
        QCOMPARE(spy.count(), 0);

        overlays->toggle(2, 9);
        overlays->clear(2);
        QCOMPARE(overlays->channels()[2], NoInput);
        QCOMPARE(spy.count(), 2);
    }

    void resetDropsUnknownInputs()
    {
        overlays->reset({5, 999, NoInput, 9});
        QCOMPARE(overlays->channels()[0], 5);
        QCOMPARE(overlays->channels()[1], NoInput);
        QCOMPARE(overlays->channels()[3], 9);
        QCOMPARE(engine->overlayCalls.size(), OverlayChannelCount);
    }
};

QTEST_GUILESS_MAIN(TestOverlayController)
#include "tst_overlaycontroller.moc"

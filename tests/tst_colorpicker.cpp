#include "ColorPickerController.h"
#include "FakeEngine.h"
#include "FrameColor.h"
#include "FrameView.h"
#include "InputModel.h"

#include <QSignalSpy>
#include <QTest>

using namespace fourclip;
using fourclip::test::FakeEngine;

// Conta-gotas do chroma key: pedido do quadro cru ao motor, respostas velhas ignoradas, cor
// média em volta do clique e a conta do quadro com faixas pretas.
class TestColorPicker : public QObject
{
    Q_OBJECT

private:
    FakeEngine *engine = nullptr;
    InputModel *inputs = nullptr;
    ColorPickerController *picker = nullptr;

    // Metade esquerda verde de chroma, metade direita cinza (a "pessoa").
    static QImage greenAndGray()
    {
        QImage image(100, 50, QImage::Format_RGB32);
        image.fill(QColor(0x1F, 0xA3, 0x4A));
        for (int y = 0; y < image.height(); ++y) {
            for (int x = image.width() / 2; x < image.width(); ++x)
                image.setPixelColor(x, y, QColor(0x40, 0x40, 0x40));
        }
        return image;
    }

private slots:
    void init()
    {
        engine = new FakeEngine(this);
        engine->rawFrames = true;
        inputs = new InputModel(this);
        Input camera;
        camera.id = 1;
        Input other;
        other.id = 2;
        inputs->setInputs({camera, other});
        picker = new ColorPickerController(engine, inputs, this);
    }

    void cleanup()
    {
        delete picker;
        delete inputs;
        delete engine;
    }

    void sampleAveragesAroundThePoint()
    {
        const QImage image = greenAndGray();
        QCOMPARE(FrameColor::hex(FrameColor::sample(image, {0.2, 0.5})), QStringLiteral("#1FA34A"));
        QCOMPARE(FrameColor::hex(FrameColor::sample(image, {0.9, 0.5})), QStringLiteral("#404040"));
        // Na divisa, metade de cada lado do quadradinho 5×5 (2 colunas verdes, 3 cinza).
        const QColor edge = FrameColor::sample(image, {0.5, 0.5});
        QVERIFY(edge.green() > 0x40 && edge.green() < 0xA3);
        QCOMPARE(FrameColor::hex(FrameColor::sample(image, {1.0, 1.0})), QStringLiteral("#404040"));
    }

    void sampleOutsideOrEmptyIsInvalid()
    {
        QVERIFY(!FrameColor::sample(greenAndGray(), {1.2, 0.5}).isValid());
        QVERIFY(!FrameColor::sample(greenAndGray(), {-0.1, 0.5}).isValid());
        QVERIFY(!FrameColor::sample(QImage(), {0.5, 0.5}).isValid());
        QVERIFY(FrameColor::hex(QColor()).isEmpty());
    }

    void openAsksTheEngine()
    {
        QSignalSpy state(picker, &ColorPickerController::stateChanged);
        picker->open(1);
        QCOMPARE(engine->inputFrameRequests, QList<InputId>{1});
        QVERIFY(picker->waiting());
        QCOMPARE(picker->inputId(), 1);
        QCOMPARE(state.count(), 1);
    }

    void unknownInputOrNoSupportIsIgnored()
    {
        picker->open(99);
        QVERIFY(engine->inputFrameRequests.isEmpty());
        engine->rawFrames = false;
        QVERIFY(!picker->available());
        picker->open(1);
        QVERIFY(engine->inputFrameRequests.isEmpty());
    }

    void frameArrivesAndPickGivesTheColor()
    {
        picker->open(1);
        QSignalSpy frame(picker, &ColorPickerController::frameChanged);
        engine->answerInputFrame(1, greenAndGray());
        QVERIFY(picker->hasFrame());
        QVERIFY(!picker->waiting());
        QCOMPARE(frame.count(), 1);

        QSignalSpy picked(picker, &ColorPickerController::picked);
        picker->pick(0.25, 0.5);
        QCOMPARE(picked.count(), 1);
        QCOMPARE(picked.first().at(0).toInt(), 1);
        QCOMPARE(picked.first().at(1).toString(), QStringLiteral("#1FA34A"));
        picker->pick(3.0, 0.5); // fora do quadro
        QCOMPARE(picked.count(), 1);
    }

    void staleAnswersAreIgnored()
    {
        picker->open(1);
        picker->open(2);
        engine->answerInputFrame(1, greenAndGray());
        QVERIFY(!picker->hasFrame());
        QVERIFY(picker->waiting());
        picker->close();
        engine->answerInputFrame(2, greenAndGray());
        QVERIFY(!picker->hasFrame());
        QCOMPARE(picker->inputId(), NoInput);
    }

    void emptyFrameFails()
    {
        picker->open(1);
        engine->answerInputFrame(1, QImage());
        QVERIFY(picker->failed());
        QVERIFY(!picker->hasFrame());
        QSignalSpy picked(picker, &ColorPickerController::picked);
        picker->pick(0.5, 0.5);
        QCOMPARE(picked.count(), 0);
    }

    void pickWithoutFrameDoesNothing()
    {
        QSignalSpy picked(picker, &ColorPickerController::picked);
        picker->pick(0.5, 0.5);
        QCOMPARE(picked.count(), 0);
    }

    void letterboxCentersTheFrame()
    {
        QCOMPARE(FrameView::letterbox({1920, 1080}, {400, 400}), QRectF(0, 87.5, 400, 225));
        QCOMPARE(FrameView::letterbox({1080, 1920}, {400, 400}), QRectF(87.5, 0, 225, 400));
        QVERIFY(FrameView::letterbox({}, {400, 400}).isEmpty());
    }
};

QTEST_MAIN(TestColorPicker)
#include "tst_colorpicker.moc"

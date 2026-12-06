#include "BlackFade.h"
#include "ObsBlackFade.h"
#include "ObsEngine.h"

#include <QElapsedTimer>
#include <QImage>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QTest>
#include <QThread>

#include <functional>
#include <memory>

using namespace fourclip;

namespace {

constexpr InputId Red = 1;
constexpr int FrameTimeoutMs = 8000;
constexpr int StallMarginMs = 300; // além dos 500 ms do fade

bool isRed(QColor color)
{
    return color.red() > 150 && color.blue() < 90;
}

bool isBlack(QColor color)
{
    return color.red() < 20 && color.green() < 20 && color.blue() < 20;
}

QColor center(const QImage &image)
{
    return image.pixelColor(image.width() / 2, image.height() / 2);
}

} // namespace

// FTB com a libobs de verdade (build com FOURCLIP_WITH_LIBOBS): o preto do canal do FTB
// (ObsBlackFade) cobre o program e sai, e o fade anda no tick de vídeo mesmo com a thread do Qt
// parada. Antes era um QVariantAnimation da interface: com ela travada, a transmissão ficava
// parada num cinza. Sem a libobs, pula.
class TestObsFadeToBlack : public QObject
{
    Q_OBJECT

private:
    QTemporaryDir dir;
    std::unique_ptr<ObsEngine> engine;
    QImage lastProgram;

    Project project() const
    {
        QImage image(640, 360, QImage::Format_RGB32);
        image.fill(QColor(220, 30, 30));
        const QString path = dir.filePath(QStringLiteral("vermelho.png"));
        image.save(path);

        Input red;
        red.id = Red;
        red.name = QStringLiteral("Vermelho");
        red.kind = InputKind::Image;
        red.settings.insert(QStringLiteral("file"), path);
        red.settings.insert(QStringLiteral("fit"), QStringLiteral("fill"));

        Project result;
        result.name = QStringLiteral("FTB");
        result.inputs = {red};
        result.program = Red;
        return result;
    }

    bool waitForProgram(const std::function<bool(QColor)> &wanted)
    {
        QElapsedTimer clock;
        clock.start();
        while (clock.elapsed() < FrameTimeoutMs) {
            QTest::qWait(30);
            if (!lastProgram.isNull() && wanted(center(lastProgram)))
                return true;
        }
        return false;
    }

    QString describe() const
    {
        return lastProgram.isNull() ? QStringLiteral("sem quadro") : center(lastProgram).name();
    }

private slots:
    void initTestCase()
    {
        QStandardPaths::setTestModeEnabled(true);
        QVERIFY(dir.isValid());
        QString error;
        engine = ObsEngine::create(&error);
        if (!engine)
            QSKIP(qPrintable(QStringLiteral("libobs não iniciou: %1").arg(error)));
        if (!engine->supportsThumbnails())
            QSKIP("motor sem miniaturas");
        connect(engine.get(), &Engine::thumbnailReady, this, [this](int key, const QImage &image) {
            if (key == ProgramThumbnailKey && !image.isNull())
                lastProgram = image;
        });
        engine->loadProject(project());
        engine->setProgramSource(Red);
        engine->setThumbnailKeys({ProgramThumbnailKey});
    }

    void cleanupTestCase() { engine.reset(); }

    void blackCoversAndUncoversTheProgram()
    {
        QVERIFY2(waitForProgram(isRed), qPrintable(describe()));
        engine->setFadeToBlack(true);
        QVERIFY2(waitForProgram(isBlack), qPrintable(describe()));
        engine->setFadeToBlack(false);
        QVERIFY2(waitForProgram(isRed), qPrintable(describe()));
    }

    // A thread do Qt parada (interface travada) não segura o fade: ele termina no tick de vídeo.
    void fadeRunsWhileTheInterfaceIsBusy()
    {
        OBSSourceAutoRelease black = ObsBlackFade::create(VideoFormat{});
        ObsBlackFade::fadeTo(black, true);
        QThread::msleep(static_cast<unsigned long>(BlackFade::DurationMs) + StallMarginMs); // sem eventos
        QCOMPARE(ObsBlackFade::level(black), 1.0);
    }
};

QTEST_MAIN(TestObsFadeToBlack)
#include "tst_obsfadetoblack.moc"

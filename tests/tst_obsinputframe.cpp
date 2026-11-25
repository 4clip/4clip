#include "ObsEngine.h"

#include <QElapsedTimer>
#include <QImage>
#include <QSignalSpy>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QTest>

#include <memory>

using namespace fourclip;

// Quadro cru do conta-gotas com a libobs de verdade (build com FOURCLIP_WITH_LIBOBS; .app com a
// libobs dentro, como o tst_obssnapshot): uma imagem verde com o chroma ligado some do program,
// mas o quadro cru continua verde, porque sai sem os filtros da aba Imagem. Sem a libobs
// iniciando nesta máquina, pula.
class TestObsInputFrame : public QObject
{
    Q_OBJECT

private:
    static constexpr int FrameTimeoutMs = 8000;

    QTemporaryDir dir;
    std::unique_ptr<ObsEngine> engine;

    QString picture(QColor color) const
    {
        QImage image(640, 360, QImage::Format_RGB32);
        image.fill(color);
        const QString path = dir.filePath(QStringLiteral("verde.png"));
        image.save(path);
        return path;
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
        Input green;
        green.id = 1;
        green.name = QStringLiteral("Fundo verde");
        green.kind = InputKind::Image;
        green.settings.insert(QStringLiteral("file"), picture(QColor(0x1F, 0xA3, 0x4A)));
        green.settings.insert(QStringLiteral("fit"), QStringLiteral("fill"));
        green.image.chroma.enabled = true;
        green.image.chroma.color = QColor(0x1F, 0xA3, 0x4A);
        Project project;
        project.name = QStringLiteral("Teste");
        project.inputs = {green};
        project.program = 1;
        engine->loadProject(project);
        engine->setProgramSource(1);
    }

    void cleanupTestCase() { engine.reset(); }

    void rawFrameIgnoresTheChromaKey()
    {
        QVERIFY(engine->supportsInputFrames());
        QSignalSpy ready(engine.get(), &Engine::inputFrameReady);
        // A imagem pode levar alguns quadros para carregar: pede de novo até vir verde.
        QColor center;
        QElapsedTimer clock;
        clock.start();
        while (clock.elapsed() < FrameTimeoutMs) {
            engine->requestInputFrame(1);
            QVERIFY(ready.wait(2000));
            const QImage frame = ready.takeLast().at(1).value<QImage>();
            if (!frame.isNull())
                center = frame.pixelColor(frame.width() / 2, frame.height() / 2);
            if (center.green() > 120)
                break;
            QTest::qWait(100);
        }
        QVERIFY2(center.green() > 120 && center.red() < 80 && center.blue() < 110, qPrintable(center.name()));
    }

    void unknownInputGivesAnEmptyFrame()
    {
        QSignalSpy ready(engine.get(), &Engine::inputFrameReady);
        engine->requestInputFrame(42);
        QVERIFY(ready.wait(2000));
        QCOMPARE(ready.first().at(0).toInt(), 42);
        QVERIFY(ready.first().at(1).value<QImage>().isNull());
    }
};

QTEST_MAIN(TestObsInputFrame)
#include "tst_obsinputframe.moc"

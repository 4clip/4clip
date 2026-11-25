#include "ApiSnapshots.h"
#include "InputModel.h"
#include "ObsEngine.h"
#include "ThumbnailHost.h"

#include <QElapsedTimer>
#include <QImage>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QTest>

#include <memory>

using namespace fourclip;

// Snapshot JPEG da API com a libobs de verdade (build com FOURCLIP_WITH_LIBOBS; .app com a libobs
// dentro, como o tst_obsdraftpreview): uma imagem vermelha no program vira um JPEG vermelho,
// pelo mesmo caminho das miniaturas da grade. Sem a libobs iniciando nesta máquina, pula.
class TestObsSnapshot : public QObject
{
    Q_OBJECT

private:
    static constexpr int FrameTimeoutMs = 8000;

    QTemporaryDir dir;
    std::unique_ptr<ObsEngine> engine;
    std::unique_ptr<InputModel> inputs;
    std::unique_ptr<ThumbnailHost> thumbnails;
    std::unique_ptr<ApiSnapshots> snapshots;

    QString picture(QColor color) const
    {
        QImage image(640, 360, QImage::Format_RGB32);
        image.fill(color);
        const QString path = dir.filePath(QStringLiteral("cor.png"));
        image.save(path);
        return path;
    }

    // Pede como o app faz (várias vezes por segundo) até chegar um quadro.
    QByteArray waitForJpeg(int key, int width)
    {
        QElapsedTimer clock;
        clock.start();
        while (clock.elapsed() < FrameTimeoutMs) {
            const ApiSnapshots::Snapshot shot = snapshots->take(key, width);
            if (shot.status == ApiSnapshots::Snapshot::Status::Ready)
                return shot.jpeg;
            QTest::qWait(100);
        }
        return {};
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
        Input red;
        red.id = 1;
        red.name = QStringLiteral("Vermelho");
        red.kind = InputKind::Image;
        red.settings.insert(QStringLiteral("file"), picture(QColor(220, 30, 30)));
        red.settings.insert(QStringLiteral("fit"), QStringLiteral("fill"));
        Project project;
        project.name = QStringLiteral("Teste");
        project.inputs = {red};
        project.program = 1;
        inputs = std::make_unique<InputModel>();
        inputs->setInputs(project.inputs);
        engine->loadProject(project);
        engine->setProgramSource(1);
        thumbnails = std::make_unique<ThumbnailHost>(engine.get());
        snapshots = std::make_unique<ApiSnapshots>(ApiSnapshots::Parts{thumbnails.get(), inputs.get(), {}});
    }

    void cleanupTestCase()
    {
        snapshots.reset();
        thumbnails.reset();
        engine.reset();
    }

    void redProgramGivesARedJpeg()
    {
        const QByteArray jpeg = waitForJpeg(ProgramThumbnailKey, 480);
        QVERIFY2(!jpeg.isEmpty(), "nenhum quadro do program em 8 s");
        QImage image;
        QVERIFY(image.loadFromData(jpeg, "JPEG"));
        QCOMPARE(image.size(), QSize(480, 270));
        const QColor center = image.pixelColor(240, 135);
        QVERIFY2(center.red() > 170 && center.green() < 80 && center.blue() < 80, qPrintable(center.name()));
    }

    void inputTargetUsesTheInputScene()
    {
        const QByteArray jpeg = waitForJpeg(1, 320);
        QVERIFY(!jpeg.isEmpty());
        QImage image;
        QVERIFY(image.loadFromData(jpeg, "JPEG"));
        QCOMPARE(image.width(), 320);
        QVERIFY(image.pixelColor(160, 90).red() > 170);
    }
};

QTEST_MAIN(TestObsSnapshot)
#include "tst_obssnapshot.moc"

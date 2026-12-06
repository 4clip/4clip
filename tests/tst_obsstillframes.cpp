#include "MediaItem.h"
#include "ObsEngine.h"
#include "PluginInput.h"

#include <QElapsedTimer>
#include <QImage>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QTest>

#include <cstdlib>
#include <functional>
#include <memory>

using namespace fourclip;

namespace {

constexpr InputId PluginInputId = 1; // Meu Hinário de mentira: quadros em memória e em arquivo
constexpr InputId ListInputId = 2;   // Lista com duas imagens
constexpr int FrameTimeoutMs = 8000;
constexpr int OffScreenTicksMs = 400; // vários quadros da libobs sem ninguém desenhar o input
const QSize CanvasSize(1920, 1080);

bool near(QColor color, QColor wanted)
{
    constexpr int Tolerance = 40;
    return std::abs(color.red() - wanted.red()) < Tolerance && std::abs(color.green() - wanted.green()) < Tolerance
           && std::abs(color.blue() - wanted.blue()) < Tolerance;
}

QColor center(const QImage &image)
{
    return image.pixelColor(image.width() / 2, image.height() / 2);
}

QImage filled(QColor color)
{
    QImage image(CanvasSize, QImage::Format_ARGB32_Premultiplied);
    image.fill(color);
    return image;
}

} // namespace

// Imagens paradas pela ObsFrameSource com a libobs de verdade (build com FOURCLIP_WITH_LIBOBS):
// o quadro do plugin chega em memória (antes, PNG gravado e lido dentro do tick de vídeo), o que
// chega com o input fora de tela aparece quando ele volta (uma fonte assíncrona perderia), o
// quadro em arquivo é lido em segundo plano e a Lista troca de imagem. Sem a libobs, pula.
class TestObsStillFrames : public QObject
{
    Q_OBJECT

private:
    QTemporaryDir dir;
    std::unique_ptr<ObsEngine> engine;
    QHash<int, QImage> frames;

    QString picture(const QString &name, QColor color) const
    {
        QImage image(640, 360, QImage::Format_RGB32);
        image.fill(color);
        const QString path = dir.filePath(name);
        image.save(path);
        return path;
    }

    Project project() const
    {
        Input plugin;
        plugin.id = PluginInputId;
        plugin.name = QStringLiteral("Hinário");
        plugin.kind = InputKind::Plugin;
        plugin.settings = PluginInput::settingsFor(QStringLiteral("br.com.teste"), QStringLiteral("hymnal"));

        Input list;
        list.id = ListInputId;
        list.name = QStringLiteral("Avisos");
        list.kind = InputKind::List;
        const QList<MediaItem> items{{picture(QStringLiteral("aviso-1.png"), Qt::red), MediaItem::Type::Image, 60.0},
                                     {picture(QStringLiteral("aviso-2.png"), Qt::blue), MediaItem::Type::Image, 60.0}};
        list.settings.insert(QStringLiteral("items"), MediaItem::toSettings(items));

        Project result;
        result.name = QStringLiteral("Imagens paradas");
        result.inputs = {plugin, list};
        return result;
    }

    // Algum quadro novo de `key` com o centro perto de `wanted` dentro do prazo.
    bool waitForCenter(int key, QColor wanted)
    {
        frames.remove(key);
        QElapsedTimer clock;
        clock.start();
        while (clock.elapsed() < FrameTimeoutMs) {
            QTest::qWait(50);
            const QImage frame = frames.value(key);
            if (!frame.isNull() && near(center(frame), wanted))
                return true;
        }
        return false;
    }

    QString describe(int key) const
    {
        const QImage frame = frames.value(key);
        return frame.isNull() ? QStringLiteral("sem quadro") : center(frame).name();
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
        QVERIFY(engine->supportsFrameImages());
        connect(engine.get(), &Engine::thumbnailReady, this,
                [this](int key, const QImage &image) { frames[key] = image; });
        engine->loadProject(project());
        engine->setThumbnailKeys({PluginInputId, ListInputId});
    }

    void cleanupTestCase() { engine.reset(); }

    void pluginImageInMemoryReachesTheVideo()
    {
        engine->setInputFrameImage(PluginInputId, filled(QColor(0, 200, 0)));
        QVERIFY2(waitForCenter(PluginInputId, QColor(0, 200, 0)), qPrintable(describe(PluginInputId)));
    }

    // Estrofe trocada com o input fora do ar e fora de tela: aparece quando ele volta a ser desenhado.
    void imageThatArrivesOffScreenIsShownLater()
    {
        engine->setThumbnailKeys({ListInputId});
        engine->setInputFrameImage(PluginInputId, filled(QColor(200, 0, 200)));
        QTest::qWait(OffScreenTicksMs);
        engine->setThumbnailKeys({PluginInputId, ListInputId});
        QVERIFY2(waitForCenter(PluginInputId, QColor(200, 0, 200)), qPrintable(describe(PluginInputId)));
    }

    // Plugin em outro processo manda arquivo: lido em segundo plano, na mesma fonte.
    void fileFrameIsReadInTheBackground()
    {
        engine->setInputFrame(PluginInputId, picture(QStringLiteral("quadro.png"), QColor(0, 0, 220)));
        QVERIFY2(waitForCenter(PluginInputId, QColor(0, 0, 220)), qPrintable(describe(PluginInputId)));
    }

    void emptyImageClearsTheFrame()
    {
        engine->setInputFrameImage(PluginInputId, {});
        QVERIFY2(waitForCenter(PluginInputId, Qt::black), qPrintable(describe(PluginInputId)));
    }

    // A próxima imagem já foi lida antes: o passo para frente e para trás troca a imagem.
    void listStepsBetweenImages()
    {
        QVERIFY2(waitForCenter(ListInputId, Qt::red), qPrintable(describe(ListInputId)));
        engine->stepSequence(ListInputId, +1);
        QVERIFY2(waitForCenter(ListInputId, Qt::blue), qPrintable(describe(ListInputId)));
        engine->stepSequence(ListInputId, -1);
        QVERIFY2(waitForCenter(ListInputId, Qt::red), qPrintable(describe(ListInputId)));
    }
};

QTEST_MAIN(TestObsStillFrames)
#include "tst_obsstillframes.moc"

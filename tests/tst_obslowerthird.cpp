#include "ObsEngine.h"

#include <QElapsedTimer>
#include <QImage>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QTest>

#include <functional>
#include <memory>

using namespace fourclip;

namespace {

constexpr InputId CameraInput = 1;    // imagem vermelha no program, no lugar da câmera
constexpr InputId LowerThirdInput = 2; // "Pregador" como lower third
constexpr InputId FullScreenInput = 3; // o mesmo texto em tela cheia
constexpr int OverlaySlot = 0;
constexpr int FrameTimeoutMs = 8000;

bool isRed(QColor color)
{
    return color.red() > 170 && color.green() < 80 && color.blue() < 80;
}

// A faixa do lower third (0x3B6FE0).
bool isBand(QColor color)
{
    return color.blue() > 180 && color.red() < 110 && color.green() > 70 && color.green() < 150;
}

// Transparente: o fundo preto da miniatura aparece.
bool isEmpty(QColor color)
{
    return color.red() < 20 && color.green() < 20 && color.blue() < 20;
}

QColor at(const QImage &image, double x, double y)
{
    return image.pixelColor(int(x * (image.width() - 1)), int(y * (image.height() - 1)));
}

// Acima da faixa (onde fica o rosto do pregador) e dentro dela, à direita do texto curto.
constexpr double AboveX = 0.5;
constexpr double AboveY = 0.3;
constexpr double BandX = 0.52;
constexpr double BandY = 0.87;

} // namespace

// Lower third com a libobs de verdade (build com FOURCLIP_WITH_LIBOBS; .app com a libobs dentro,
// como o tst_obssnapshot): o input "Título · lower third" desenha só a faixa embaixo, com o
// resto do quadro transparente, e como overlay deixa a câmera aparecer acima da faixa. Antes,
// todo Título saía em tela cheia com fundo opaco e cobria a câmera. Sem a libobs, pula.
class TestObsLowerThird : public QObject
{
    Q_OBJECT

private:
    QTemporaryDir dir;
    std::unique_ptr<ObsEngine> engine;
    QHash<int, QImage> frames;

    QString picture(QColor color) const
    {
        QImage image(640, 360, QImage::Format_RGB32);
        image.fill(color);
        const QString path = dir.filePath(QStringLiteral("camera.png"));
        image.save(path);
        return path;
    }

    static Input title(InputId id, SlideLayout layout)
    {
        Input input;
        input.id = id;
        input.name = QStringLiteral("Pregador %1").arg(id);
        input.kind = InputKind::Title;
        input.slide = {QStringLiteral("Pr. João"), QStringLiteral("Pastor titular"), layout};
        return input;
    }

    Project project() const
    {
        Input camera;
        camera.id = CameraInput;
        camera.name = QStringLiteral("Câmera");
        camera.kind = InputKind::Image;
        camera.settings.insert(QStringLiteral("file"), picture(QColor(220, 30, 30)));
        camera.settings.insert(QStringLiteral("fit"), QStringLiteral("fill"));

        Project result;
        result.name = QStringLiteral("Lower third");
        result.inputs = {camera, title(LowerThirdInput, SlideLayout::LowerThird),
                         title(FullScreenInput, SlideLayout::FullScreen)};
        result.program = CameraInput;
        return result;
    }

    // Algum quadro novo de `key` satisfaz `wanted` dentro do prazo (os anteriores não contam).
    bool waitFor(int key, const std::function<bool(const QImage &)> &wanted)
    {
        frames.remove(key);
        QElapsedTimer clock;
        clock.start();
        while (clock.elapsed() < FrameTimeoutMs) {
            QTest::qWait(50);
            const QImage frame = frames.value(key);
            if (!frame.isNull() && wanted(frame))
                return true;
        }
        return false;
    }

    QString describe(int key) const
    {
        const QImage frame = frames.value(key);
        if (frame.isNull())
            return QStringLiteral("sem quadro");
        return QStringLiteral("acima %1, faixa %2")
            .arg(at(frame, AboveX, AboveY).name(), at(frame, BandX, BandY).name());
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
        connect(engine.get(), &Engine::thumbnailReady, this,
                [this](int key, const QImage &image) { frames[key] = image; });
        engine->loadProject(project());
        engine->setProgramSource(CameraInput);
        engine->setThumbnailKeys({ProgramThumbnailKey, LowerThirdInput, FullScreenInput});
    }

    void cleanupTestCase() { engine.reset(); }

    // Sozinho, o lower third é a faixa e nada mais: acima dela o quadro é transparente.
    void lowerThirdIsTransparentAboveTheBand()
    {
        QVERIFY2(waitFor(LowerThirdInput, [](const QImage &image) {
                     return isEmpty(at(image, AboveX, AboveY)) && isBand(at(image, BandX, BandY));
                 }),
                 qPrintable(describe(LowerThirdInput)));
    }

    // Como overlay, a câmera continua aparecendo acima da faixa.
    void lowerThirdOverlayKeepsTheCameraVisible()
    {
        engine->setOverlay(OverlaySlot, LowerThirdInput);
        QVERIFY2(waitFor(ProgramThumbnailKey, [](const QImage &image) {
                     return isRed(at(image, AboveX, AboveY)) && isBand(at(image, BandX, BandY));
                 }),
                 qPrintable(describe(ProgramThumbnailKey)));
    }

    // Tela cheia continua cobrindo o quadro todo (fundo opaco), como antes.
    void fullScreenTitleStillCoversTheCamera()
    {
        engine->setOverlay(OverlaySlot, FullScreenInput);
        QVERIFY2(waitFor(ProgramThumbnailKey, [](const QImage &image) {
                     const QColor above = at(image, AboveX, AboveY);
                     return !isRed(above) && !isEmpty(above);
                 }),
                 qPrintable(describe(ProgramThumbnailKey)));
        engine->setOverlay(OverlaySlot, NoInput);
    }
};

QTEST_MAIN(TestObsLowerThird)
#include "tst_obslowerthird.moc"

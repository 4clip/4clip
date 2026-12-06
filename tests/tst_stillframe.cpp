#include "ImageDecode.h"
#include "StillFrame.h"

#include <QImage>
#include <QTemporaryDir>
#include <QTest>

using namespace fourclip;

namespace {

QColor centerOf(const QImage &image)
{
    return image.pixelColor(image.width() / 2, image.height() / 2);
}

} // namespace

// A imagem que a fonte de vídeo mostra (ObsFrameSource) chega pronta: lida fora da thread de vídeo,
// no formato que sobe direto para a GPU, e o pedido mais novo sempre vence.
class TestStillFrame : public QObject
{
    Q_OBJECT

private:
    QTemporaryDir dir;

    QString picture(const QString &name, QSize size, QColor color) const
    {
        QImage image(size, QImage::Format_RGB32);
        image.fill(color);
        const QString path = dir.filePath(name);
        image.save(path);
        return path;
    }

    // A troca pendente depois que as leituras em segundo plano terminam.
    static std::optional<QImage> pendingAfterReads(StillFrame &frame)
    {
        StillFrame::waitForReads();
        return frame.takePending();
    }

private slots:
    void initTestCase() { QVERIFY(dir.isValid()); }

    void decodedImageIsReadyForTheGpu()
    {
        const QImage image = ImageDecode::read(picture(QStringLiteral("a.png"), {64, 36}, Qt::red), {});
        QCOMPARE(image.format(), QImage::Format_ARGB32_Premultiplied);
        QCOMPARE(image.size(), QSize(64, 36));
        QCOMPARE(centerOf(image), QColor(Qt::red));
    }

    // Foto maior que o quadro encolhe na mesma proporção; menor fica como está.
    void largeImagesShrinkToTheBounds()
    {
        const QString big = picture(QStringLiteral("grande.png"), {4000, 1000}, Qt::blue);
        QCOMPARE(ImageDecode::read(big, {1920, 1080}).size(), QSize(1920, 480));
        QCOMPARE(ImageDecode::read(big, {}).size(), QSize(4000, 1000));
        const QString small = picture(QStringLiteral("pequena.png"), {320, 180}, Qt::blue);
        QCOMPARE(ImageDecode::read(small, {1920, 1080}).size(), QSize(320, 180));
    }

    void missingFileGivesNullImage()
    {
        QVERIFY(ImageDecode::read(dir.filePath(QStringLiteral("nao-existe.png")), {}).isNull());
    }

    void shownImageIsPendingOnce()
    {
        const auto frame = StillFrame::create();
        QVERIFY(!frame->takePending());
        QImage green(8, 8, QImage::Format_ARGB32_Premultiplied);
        green.fill(Qt::green);
        frame->show(green);
        const std::optional<QImage> pending = frame->takePending();
        QVERIFY(pending);
        QCOMPARE(centerOf(*pending), QColor(Qt::green));
        QVERIFY(!frame->takePending()); // a thread de vídeo só sobe a textura uma vez
    }

    // Quadro de plugin em outro formato vira ARGB32 premultiplicado antes de ir ao vídeo.
    void shownImageIsConvertedForTheGpu()
    {
        const auto frame = StillFrame::create();
        QImage rgb(8, 8, QImage::Format_RGB888);
        rgb.fill(Qt::yellow);
        frame->show(rgb);
        QCOMPARE(frame->takePending()->format(), QImage::Format_ARGB32_Premultiplied);
    }

    void loadedFileArrivesInTheBackground()
    {
        const auto frame = StillFrame::create();
        QVERIFY(!frame->load(picture(QStringLiteral("b.png"), {16, 9}, Qt::magenta)));
        const std::optional<QImage> pending = pendingAfterReads(*frame);
        QVERIFY(pending);
        QCOMPARE(centerOf(*pending), QColor(Qt::magenta));
    }

    // O plugin manda um quadro novo enquanto o arquivo anterior ainda era lido: o arquivo chega
    // depois e não pode cobrir o quadro novo.
    void newerRequestWinsOverALateRead()
    {
        const auto frame = StillFrame::create();
        frame->load(picture(QStringLiteral("lento.png"), {2000, 2000}, Qt::red));
        QImage blue(8, 8, QImage::Format_ARGB32_Premultiplied);
        blue.fill(Qt::blue);
        frame->show(blue);
        const std::optional<QImage> pending = pendingAfterReads(*frame);
        QVERIFY(pending);
        QCOMPARE(centerOf(*pending), QColor(Qt::blue));
    }

    // A próxima página já lida aparece na hora, sem esperar leitura.
    void upcomingFilesAreReadAhead()
    {
        const QString first = picture(QStringLiteral("p1.png"), {16, 9}, Qt::red);
        const QString second = picture(QStringLiteral("p2.png"), {16, 9}, Qt::green);
        const auto frame = StillFrame::create();
        frame->load(first, {second});
        QVERIFY(pendingAfterReads(*frame));
        QVERIFY(frame->isCached(second));

        QVERIFY(frame->load(second, {first})); // já estava lida
        const std::optional<QImage> pending = frame->takePending();
        QVERIFY(pending);
        QCOMPARE(centerOf(*pending), QColor(Qt::green));
    }

    // O cache guarda só o pedido e os próximos: uma lista longa não enche a memória.
    void cacheKeepsOnlyTheCurrentAndUpcoming()
    {
        const QString a = picture(QStringLiteral("c1.png"), {16, 9}, Qt::red);
        const QString b = picture(QStringLiteral("c2.png"), {16, 9}, Qt::green);
        const QString c = picture(QStringLiteral("c3.png"), {16, 9}, Qt::blue);
        const auto frame = StillFrame::create();
        frame->load(a, {b});
        StillFrame::waitForReads();
        frame->load(c);
        StillFrame::waitForReads();
        QVERIFY(frame->isCached(c));
        QVERIFY(!frame->isCached(a));
        QVERIFY(!frame->isCached(b));
    }

    // A fonte refeita no ar lê a imagem na hora: o próximo quadro já tem a página.
    void loadNowIsPendingWithoutWaiting()
    {
        const auto frame = StillFrame::create();
        frame->loadNow(picture(QStringLiteral("agora.png"), {16, 9}, Qt::cyan));
        const std::optional<QImage> pending = frame->takePending();
        QVERIFY(pending);
        QCOMPARE(centerOf(*pending), QColor(Qt::cyan));
    }

    // A fonte some no meio de uma leitura (input removido): a leitura termina sem tocar nela.
    void readOutlivesTheFrame()
    {
        StillFrame::create()->load(picture(QStringLiteral("orfa.png"), {1500, 1500}, Qt::gray));
        StillFrame::waitForReads();
    }
};

QTEST_MAIN(TestStillFrame)
#include "tst_stillframe.moc"

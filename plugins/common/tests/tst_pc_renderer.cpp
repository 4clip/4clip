#include "SlideRenderer.h"

#include <QImage>
#include <QTemporaryDir>
#include <QTest>

using namespace fourclip::plugincommon;

namespace {

const QColor LyricColor(0, 255, 0);
const QColor ChorusColor(255, 0, 255);
const QColor DefaultBackground(0x14, 0x29, 0x21);

PresentationSetting setting(PresentationSetting::Style style = PresentationSetting::Style::Fullscreen)
{
    PresentationSetting result;
    result.style = style;
    result.lyricColor = LyricColor;
    result.chorusColor = ChorusColor;
    return result;
}

Slide slide(const QString &text, bool chorus = false)
{
    return Slide { text, chorus, false, 0, 0 };
}

int countPixels(const QImage &image, const QColor &color)
{
    int count = 0;
    for (int y = 0; y < image.height(); ++y)
        for (int x = 0; x < image.width(); ++x)
            count += image.pixelColor(x, y) == color ? 1 : 0;
    return count;
}

// Primeira e última linha (y) com algum pixel da cor; {-1, -1} se não há.
QPair<int, int> rowsWith(const QImage &image, const QColor &color)
{
    QPair<int, int> rows { -1, -1 };
    for (int y = 0; y < image.height(); ++y) {
        for (int x = 0; x < image.width(); ++x) {
            if (image.pixelColor(x, y) != color)
                continue;
            rows.first = rows.first < 0 ? y : rows.first;
            rows.second = y;
            break;
        }
    }
    return rows;
}

QString manyLines(int count)
{
    QStringList lines;
    for (int i = 0; i < count; ++i)
        lines.append(QStringLiteral("Linha longa número %1 da letra do hino").arg(i));
    return lines.join(QLatin1Char('\n'));
}

QList<QPoint> corners(const QImage &image)
{
    const int right = image.width() - 1;
    const int bottom = image.height() - 1;
    return { { 0, 0 }, { right, 0 }, { 0, bottom }, { right, bottom } };
}

} // namespace

class RendererTest : public QObject
{
    Q_OBJECT

private slots:
    void fullscreenPaintsBackgroundColor()
    {
        SlideRenderer renderer;
        const QImage image = renderer.render(setting(), slide(QStringLiteral("Santo, santo")));
        QCOMPARE(image.size(), QSize(1920, 1080));
        QCOMPARE(image.format(), QImage::Format_ARGB32_Premultiplied);
        for (const QPoint &corner : corners(image))
            QCOMPARE(image.pixelColor(corner), DefaultBackground);
    }

    void appearanceBackgroundColor()
    {
        PresentationSetting custom = setting();
        custom.hasAppearance = true;
        custom.appearance.backgroundColor = QColor(200, 10, 10);
        const QImage image = SlideRenderer().render(custom, slide(QStringLiteral("Santo")));
        QCOMPARE(image.pixelColor(0, 0), QColor(200, 10, 10));
    }

    void backgroundImageCoversFrame()
    {
        QTemporaryDir dir;
        QImage source(QSize(40, 30), QImage::Format_RGB32);
        source.fill(QColor(0, 0, 250));
        const QString file = dir.filePath(QStringLiteral("fundo.png"));
        QVERIFY(source.save(file));
        PresentationSetting withImage = setting();
        withImage.hasBackgroundImage = true;
        withImage.backgroundImageFile = file;
        const QImage image = SlideRenderer().render(withImage, slide(QStringLiteral("Santo")));
        for (const QPoint &corner : corners(image))
            QCOMPARE(image.pixelColor(corner), QColor(0, 0, 250));
    }

    // Fundo transparente: sem a cor da configuração, só a imagem (que já vem sem o preto).
    void transparentBackgroundSkipsTheColor()
    {
        RenderOptions options;
        options.transparentBackground = true;
        const QImage image = SlideRenderer().render(setting(), slide(QStringLiteral("Santo")), options);
        for (const QPoint &corner : corners(image))
            QCOMPARE(image.pixelColor(corner).alpha(), 0);
    }

    void lowerThirdIsTransparentWithDarkBoxAtBottom()
    {
        const QImage image = SlideRenderer().render(setting(PresentationSetting::Style::LowerThird),
                                                    slide(QStringLiteral("Santo, santo")));
        for (const QPoint &corner : corners(image))
            QCOMPARE(image.pixelColor(corner).alpha(), 0);
        QCOMPARE(image.pixelColor(960, 300).alpha(), 0);
        // Caixa: 92% de largura, 4% de margem embaixo, #000000b0.
        const QColor box = image.pixelColor(120, 995);
        QCOMPARE(box.alpha(), 0xb0);
        QCOMPARE(box.red(), 0);
        QVERIFY(countPixels(image, LyricColor) > 100);
        const QPair<int, int> text = rowsWith(image, LyricColor);
        QVERIFY(text.first > 1080 * 0.6);
    }

    void textUsesLyricColor()
    {
        const QImage image = SlideRenderer().render(setting(), slide(QStringLiteral("Santo, santo")));
        QVERIFY(countPixels(image, LyricColor) > 100);
        QCOMPARE(countPixels(image, ChorusColor), 0);
    }

    void chorusUsesChorusColor()
    {
        const QImage image = SlideRenderer().render(setting(), slide(QStringLiteral("Aleluia"), true));
        QVERIFY(countPixels(image, ChorusColor) > 100);
        QCOMPARE(countPixels(image, LyricColor), 0);
    }

    void hiddenShowsOnlyBackground()
    {
        RenderOptions options;
        options.hidden = true;
        const QImage image = SlideRenderer().render(setting(), slide(QStringLiteral("Santo")), options);
        QCOMPARE(countPixels(image, LyricColor), 0);
        QCOMPARE(countPixels(image, DefaultBackground), 1920 * 1080);

        const QImage lower = SlideRenderer().render(setting(PresentationSetting::Style::LowerThird),
                                                    slide(QStringLiteral("Santo")), options);
        QCOMPARE(lower.pixelColor(120, 995).alpha(), 0);
    }

    void endSlideShowsOnlyBackground()
    {
        Slide end;
        end.end = true;
        const QImage image = SlideRenderer().render(setting(), end);
        QCOMPARE(countPixels(image, DefaultBackground), 1920 * 1080);
    }

    void longTextShrinksToFit()
    {
        const QImage image = SlideRenderer().render(setting(), slide(manyLines(30)));
        const QPair<int, int> rows = rowsWith(image, LyricColor);
        QVERIFY(rows.first >= 0);
        QVERIFY2(rows.second - rows.first < 1080 * 0.85, qPrintable(QString::number(rows.second - rows.first)));
        QVERIFY(rows.first > 0 && rows.second < 1079);

        const QPair<int, int> shortRows = rowsWith(SlideRenderer().render(setting(), slide(QStringLiteral("Uma"))),
                                                   LyricColor);
        const QPair<int, int> twoRows = rowsWith(SlideRenderer().render(setting(), slide(manyLines(2))), LyricColor);
        QVERIFY(twoRows.second - twoRows.first > shortRows.second - shortRows.first);
    }

    void lowerThirdLongTextStaysInLowerArea()
    {
        const QImage image = SlideRenderer().render(setting(PresentationSetting::Style::LowerThird),
                                                    slide(manyLines(12)));
        const QPair<int, int> rows = rowsWith(image, LyricColor);
        QVERIFY(rows.first >= 1080 * 0.5);
        QVERIFY(rows.second < 1080 - 1920 * 0.04);
    }

    void referenceIsDrawnBelowText()
    {
        RenderOptions options;
        options.reference = QStringLiteral("Hino 15");
        const QPair<int, int> plain = rowsWith(SlideRenderer().render(setting(), slide(QStringLiteral("Santo"))),
                                               LyricColor);
        const QPair<int, int> withReference = rowsWith(
            SlideRenderer().render(setting(), slide(QStringLiteral("Santo")), options), LyricColor);
        QVERIFY(withReference.second > plain.second);
    }

    void appearanceBoxAndPosition()
    {
        PresentationSetting custom = setting();
        custom.hasAppearance = true;
        custom.appearance.boxEnabled = true;
        custom.appearance.boxColor = QColor(0, 0, 255);
        custom.appearance.boxOpacity = 100;
        custom.appearance.boxPosition = Appearance::Position::Top;
        custom.appearance.boxWidth = 50;
        custom.appearance.borderRadius = 0;
        const QImage image = SlideRenderer().render(custom, slide(QStringLiteral("Santo")));
        // Caixa de 50% centralizada, margem de 4% em cima.
        QCOMPARE(image.pixelColor(490, 80), QColor(0, 0, 255));
        QCOMPARE(image.pixelColor(470, 80), DefaultBackground);
        QCOMPARE(image.pixelColor(960, 70), DefaultBackground);
        const QPair<int, int> rows = rowsWith(image, LyricColor);
        QVERIFY(rows.second < 400);
    }

    void scalesToFrameSize()
    {
        RenderOptions options;
        options.size = QSize(1280, 720);
        const QImage image = SlideRenderer().render(setting(), slide(QStringLiteral("Santo")), options);
        QCOMPARE(image.size(), QSize(1280, 720));
        QVERIFY(countPixels(image, LyricColor) > 50);
    }
};

QTEST_MAIN(RendererTest)
#include "tst_pc_renderer.moc"

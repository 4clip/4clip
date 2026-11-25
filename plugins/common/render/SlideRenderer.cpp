#include "SlideRenderer.h"

#include "TextBoxPainter.h"
#include "TextBoxStyle.h"

#include <QPainter>

namespace fourclip::plugincommon {

namespace {

bool isLowerThird(const PresentationSetting &setting)
{
    return setting.style == PresentationSetting::Style::LowerThird;
}

// Como o panel.html: `text + "\n\n" + reference` quando há referência.
QString lyricText(const Slide &slide, const RenderOptions &options)
{
    if (options.reference.isEmpty())
        return slide.text;
    return slide.text + QStringLiteral("\n\n") + options.reference;
}

} // namespace

QImage SlideRenderer::render(const PresentationSetting &setting, const Slide &slide, const RenderOptions &options)
{
    QImage image(options.size, QImage::Format_ARGB32_Premultiplied);
    image.fill(Qt::transparent);
    if (image.isNull())
        return image;
    QPainter painter(&image);
    const QRectF frame(QPointF(0, 0), QSizeF(options.size));
    paintBackground(painter, setting, frame);
    if (!options.hidden && !slide.end)
        paintLyric(painter, setting, slide, options);
    return image;
}

// Lower third fica transparente para entrar por cima de outra fonte.
void SlideRenderer::paintBackground(QPainter &painter, const PresentationSetting &setting, const QRectF &frame)
{
    if (!isLowerThird(setting))
        m_background.paint(painter, frame, setting);
}

void SlideRenderer::paintLyric(QPainter &painter, const PresentationSetting &setting, const Slide &slide,
                               const RenderOptions &options)
{
    const TextBoxPainter box(TextBoxStyle::from(setting, options.size));
    const QColor color = slide.chorus ? setting.chorusColor : setting.lyricColor;
    box.paint(painter, QRectF(QPointF(0, 0), QSizeF(options.size)),
              TextBoxPainter::Text { lyricText(slide, options), color, setting.fontSize });
}

} // namespace fourclip::plugincommon

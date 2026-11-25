#include "TextBoxPainter.h"

#include "WrappedText.h"

#include <QImage>
#include <QPainter>
#include <QPainterPath>

#include <algorithm>
#include <cmath>

namespace fourclip::plugincommon {

namespace {

constexpr qreal ReferenceWidth = 1920.0;
constexpr int MinFontSize = 16;
constexpr int MaxFontSize = 120;
constexpr int MinFittedFontSize = 12;
// text-shadow: 0 2px 3px #000
constexpr qreal ShadowOffsetY = 2;
constexpr qreal ShadowBlur = 3;

// Desfoque barato: reduz e amplia com filtro suave (aprox. do blur do CSS).
QImage blurred(const QImage &image, qreal radius)
{
    if (radius < 1)
        return image;
    const QSize small = (QSizeF(image.size()) / radius).toSize().expandedTo(QSize(1, 1));
    return image.scaled(small, Qt::IgnoreAspectRatio, Qt::SmoothTransformation)
        .scaled(image.size(), Qt::IgnoreAspectRatio, Qt::SmoothTransformation);
}

} // namespace

TextBoxPainter::TextBoxPainter(const TextBoxStyle &style)
    : m_style(style)
{
}

QRectF TextBoxPainter::boxRect(const QRectF &frame, qreal textHeight) const
{
    const qreal height = textHeight + 2 * (m_style.paddingY + m_style.borderWidth);
    const qreal x = frame.left() + (frame.width() - m_style.width) / 2;
    qreal y = frame.top() + m_style.marginTop;
    if (m_style.anchor == TextBoxStyle::Anchor::Bottom)
        y = frame.bottom() - m_style.marginBottom - height;
    else if (m_style.anchor == TextBoxStyle::Anchor::Center)
        y += (frame.height() - m_style.marginTop - m_style.marginBottom - height) / 2;
    return QRectF(x, y, m_style.width, height);
}

QRectF TextBoxPainter::paint(QPainter &painter, const QRectF &frame, const Text &text) const
{
    const WrappedText wrapped = layout(frame, text);
    const QRectF box = boxRect(frame, wrapped.height());
    paintBox(painter, box);
    const qreal inset = m_style.borderWidth;
    const QPointF topLeft = box.topLeft() + QPointF(inset + m_style.paddingX, inset + m_style.paddingY);
    if (m_style.textShadow)
        paintShadow(painter, wrapped, topLeft);
    wrapped.draw(painter, topLeft, m_style.textAlign, text.color);
    return box;
}

// Função `fit` do panel.html: começa no tamanho da configuração (16–120, escalado) e desce de
// 1 em 1 px até texto + padding caberem na altura máxima.
WrappedText TextBoxPainter::layout(const QRectF &frame, const Text &text) const
{
    const qreal scale = frame.width() / ReferenceWidth;
    WrappedText::Fit fit;
    fit.startPixelSize = qRound(std::clamp(text.fontSize, MinFontSize, MaxFontSize) * scale);
    fit.minPixelSize = std::max(1, qRound(MinFittedFontSize * scale));
    fit.maxHeight = m_style.maxContentHeight - 2 * m_style.paddingY;
    return WrappedText::fitted(text.content, m_style.textWidth(), fit);
}

void TextBoxPainter::paintBox(QPainter &painter, const QRectF &box) const
{
    painter.save();
    painter.setRenderHint(QPainter::Antialiasing);
    QPainterPath outer;
    outer.addRoundedRect(box, m_style.radius, m_style.radius);
    painter.fillPath(outer, m_style.boxColor);
    if (m_style.borderWidth > 0) {
        const qreal half = m_style.borderWidth / 2;
        const qreal radius = std::max<qreal>(0, m_style.radius - half);
        painter.setPen(QPen(m_style.borderColor, m_style.borderWidth));
        painter.setBrush(Qt::NoBrush);
        painter.drawRoundedRect(box.adjusted(half, half, -half, -half), radius, radius);
    }
    painter.restore();
}

void TextBoxPainter::paintShadow(QPainter &painter, const WrappedText &wrapped, const QPointF &topLeft) const
{
    const QRectF frame(QPointF(0, 0), QSizeF(painter.device()->width(), painter.device()->height()));
    const qreal scale = frame.width() / ReferenceWidth;
    QImage layer(frame.size().toSize(), QImage::Format_ARGB32_Premultiplied);
    layer.fill(Qt::transparent);
    {
        QPainter layerPainter(&layer);
        wrapped.draw(layerPainter, topLeft + QPointF(0, ShadowOffsetY * scale), m_style.textAlign, Qt::black);
    }
    painter.drawImage(QPointF(0, 0), blurred(layer, ShadowBlur * scale));
}

} // namespace fourclip::plugincommon

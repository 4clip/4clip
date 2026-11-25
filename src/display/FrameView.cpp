#include "FrameView.h"

#include "ColorPickerController.h"

#include <QPainter>

namespace fourclip {

FrameView::FrameView(QQuickItem *parent)
    : QQuickPaintedItem(parent)
{
    connect(this, &QQuickItem::widthChanged, this, [this] { update(); });
    connect(this, &QQuickItem::heightChanged, this, [this] { update(); });
}

void FrameView::setPicker(ColorPickerController *picker)
{
    if (m_picker == picker)
        return;
    disconnect(m_frameConnection);
    m_picker = picker;
    if (picker)
        m_frameConnection = connect(picker, &ColorPickerController::frameChanged, this, [this] { update(); });
    emit pickerChanged();
    update();
}

void FrameView::paint(QPainter *painter)
{
    if (!m_picker || !m_picker->hasFrame())
        return;
    painter->setRenderHint(QPainter::SmoothPixmapTransform);
    painter->drawImage(imageRect(), m_picker->frame());
}

QPointF FrameView::framePointAt(qreal x, qreal y) const
{
    const QRectF rect = imageRect();
    if (rect.isEmpty() || !rect.contains(QPointF(x, y)))
        return {-1.0, -1.0};
    return {(x - rect.left()) / rect.width(), (y - rect.top()) / rect.height()};
}

QRectF FrameView::letterbox(QSizeF frame, QSizeF area)
{
    if (frame.isEmpty() || area.isEmpty())
        return {};
    const QSizeF fitted = frame.scaled(area, Qt::KeepAspectRatio);
    return {QPointF((area.width() - fitted.width()) / 2, (area.height() - fitted.height()) / 2), fitted};
}

QRectF FrameView::imageRect() const
{
    if (!m_picker || !m_picker->hasFrame())
        return {};
    return letterbox(QSizeF(m_picker->frame().size()), size());
}

} // namespace fourclip

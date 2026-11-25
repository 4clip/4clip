#include "QrCodeView.h"

#include <QPainter>
#include <QQuickWindow>

#include <algorithm>

namespace fourclip {

QrCodeView::QrCodeView(QQuickItem *parent)
    : QQuickPaintedItem(parent)
{
    setAntialiasing(false);
}

void QrCodeView::setText(const QString &text)
{
    if (m_text == text)
        return;
    m_text = text;
    m_code = text.isEmpty() ? std::nullopt : QrCode::encode(text.toUtf8());
    emit textChanged();
    update();
}

// Módulos inteiros (sem borrar a borda deles); a sobra vira margem branca em volta.
void QrCodeView::paint(QPainter *painter)
{
    const QRectF area = boundingRect();
    painter->fillRect(area, Qt::white);
    if (!m_code)
        return;
    const qreal ratio = window() ? window()->effectiveDevicePixelRatio() : 1.0;
    const int modules = m_code->size() + 2 * QrCode::QuietZone;
    const int modulePixels = std::max(1, int(std::min(area.width(), area.height()) * ratio) / modules);
    const QImage image = render(*m_code, modulePixels);
    const QSizeF shown(image.width() / ratio, image.height() / ratio);
    const QPointF origin((area.width() - shown.width()) / 2, (area.height() - shown.height()) / 2);
    painter->drawImage(QRectF(origin, shown), image);
}

QImage QrCodeView::render(const QrCode &code, int modulePixels)
{
    const int side = (code.size() + 2 * QrCode::QuietZone) * modulePixels;
    QImage image(side, side, QImage::Format_RGB32);
    image.fill(Qt::white);
    QPainter painter(&image);
    for (int y = 0; y < code.size(); ++y) {
        for (int x = 0; x < code.size(); ++x) {
            if (code.isDark(x, y))
                painter.fillRect((x + QrCode::QuietZone) * modulePixels, (y + QrCode::QuietZone) * modulePixels,
                                 modulePixels, modulePixels, Qt::black);
        }
    }
    return image;
}

} // namespace fourclip

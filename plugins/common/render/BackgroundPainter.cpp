#include "BackgroundPainter.h"

#include <QPainter>
#include <QRectF>

#include <algorithm>

namespace fourclip::plugincommon {

namespace {

QColor backgroundColor(const PresentationSetting &setting)
{
    return setting.hasAppearance ? setting.appearance.backgroundColor : BackgroundPainter::DefaultColor;
}

bool wantsImage(const PresentationSetting &setting)
{
    const bool chosen = !setting.hasAppearance || setting.appearance.backgroundImage;
    return chosen && setting.hasBackgroundImage && !setting.backgroundImageFile.isEmpty();
}

qreal verticalOffset(qreal free, Appearance::Position position)
{
    switch (position) {
    case Appearance::Position::Top: return 0;
    case Appearance::Position::Bottom: return free;
    case Appearance::Position::Center: break;
    }
    return free / 2;
}

} // namespace

void BackgroundPainter::paint(QPainter &painter, const QRectF &frame, const PresentationSetting &setting)
{
    painter.fillRect(frame, backgroundColor(setting));
    paintImage(painter, frame, setting);
}

void BackgroundPainter::paintImage(QPainter &painter, const QRectF &frame, const PresentationSetting &setting)
{
    const QImage &image = imageFor(setting);
    if (image.isNull())
        return;
    const Appearance *appearance = setting.hasAppearance ? &setting.appearance : nullptr;
    painter.save();
    painter.setClipRect(frame);
    painter.setRenderHint(QPainter::SmoothPixmapTransform);
    painter.drawImage(imageRect(image.size(), frame, appearance), image);
    painter.restore();
}

const QImage &BackgroundPainter::imageFor(const PresentationSetting &setting)
{
    static const QImage None;
    if (!wantsImage(setting))
        return None;
    if (setting.backgroundImageFile != m_imageFile) {
        m_imageFile = setting.backgroundImageFile;
        m_image = QImage(m_imageFile);
    }
    return m_image;
}

// Sem appearance o panel.html usa `cover` centralizado.
QRectF BackgroundPainter::imageRect(const QSizeF &image, const QRectF &frame, const Appearance *appearance)
{
    const qreal widthRatio = frame.width() / image.width();
    const qreal heightRatio = frame.height() / image.height();
    const bool contain = appearance && appearance->backgroundContain;
    const qreal scale = contain ? std::min(widthRatio, heightRatio) : std::max(widthRatio, heightRatio);
    const QSizeF size = image * scale;
    const Appearance::Position position = appearance ? appearance->backgroundPosition : Appearance::Position::Center;
    const QPointF topLeft(frame.left() + (frame.width() - size.width()) / 2,
                          frame.top() + verticalOffset(frame.height() - size.height(), position));
    return QRectF(topLeft, size);
}

} // namespace fourclip::plugincommon

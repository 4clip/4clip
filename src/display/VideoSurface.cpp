#include "VideoSurface.h"

#include "DisplayHost.h"

#include <QPlatformSurfaceEvent>
#include <QQuickWindow>
#include <QWindow>

#include <algorithm>

namespace fourclip {

VideoSurface::VideoSurface(QQuickItem *parent)
    : QQuickItem(parent)
{
    // O item em si não desenha nada; só posiciona a janela nativa.
    setFlag(ItemHasContents, false);
}

VideoSurface::~VideoSurface()
{
    releaseDisplay();
}

void VideoSurface::setHost(DisplayHost *host)
{
    if (m_host == host)
        return;
    releaseDisplay();
    m_host = host;
    emit hostChanged();
    polish();
}

void VideoSurface::setTarget(VideoTarget::Value target)
{
    if (m_target == target)
        return;
    m_target = target;
    emit targetChanged();
    recreateDisplay();
}

void VideoSurface::setInputId(int inputId)
{
    if (m_inputId == inputId)
        return;
    m_inputId = inputId;
    emit inputIdChanged();
    if (m_target == VideoTarget::Input)
        recreateDisplay();
}

void VideoSurface::itemChange(ItemChange change, const ItemChangeData &value)
{
    QQuickItem::itemChange(change, value);
    if (change == ItemSceneChange)
        attachToWindow(value.window);
    else if (change == ItemVisibleHasChanged)
        polish();
}

void VideoSurface::geometryChange(const QRectF &newGeometry, const QRectF &oldGeometry)
{
    QQuickItem::geometryChange(newGeometry, oldGeometry);
    polish();
}

void VideoSurface::updatePolish()
{
    syncNativeWindow();
}

void VideoSurface::attachToWindow(QQuickWindow *window)
{
    if (m_window == window)
        return;
    releaseDisplay();
    if (m_window)
        disconnect(m_window, nullptr, this, nullptr);

    m_window = window;
    if (!m_window)
        return;

    // Ancestrais podem mover o item (layouts) sem mudar a geometria dele: confere a
    // posição na cena a cada quadro, o que é barato.
    connect(m_window, &QQuickWindow::afterAnimating, this, [this] {
        if (sceneRect() != m_lastRect)
            polish();
    });
    connect(m_window, &QWindow::visibleChanged, this, [this] { polish(); });
    polish();
}

void VideoSurface::syncNativeWindow()
{
    if (!shouldShow()) {
        if (m_native)
            m_native->hide();
        setShown(false);
        return;
    }

    const QRect rect = sceneRect();
    m_lastRect = rect;

    if (!m_native) {
        m_native = std::make_unique<QWindow>(m_window.data());
        m_native->setFlag(Qt::WindowTransparentForInput); // cliques continuam indo para o QML
        m_native->installEventFilter(this);
    }
    m_native->setGeometry(rect);
    m_native->show();

    const QSize pixelSize = rect.size() * m_window->devicePixelRatio();
    ensureDisplay(pixelSize);
    setShown(m_display != NoDisplay);
}

// O Qt destrói a superfície nativa (NSView) junto com a janela de cima, por exemplo ao
// fechar a janela do telão. O motor ainda desenha nela em outra thread: o display tem de
// sair antes, ou o app cai. A janela nativa em si continua; ao reaparecer, ganha display novo.
bool VideoSurface::eventFilter(QObject *watched, QEvent *event)
{
    if (watched == m_native.get() && event->type() == QEvent::PlatformSurface) {
        const auto type = static_cast<QPlatformSurfaceEvent *>(event)->surfaceEventType();
        if (type == QPlatformSurfaceEvent::SurfaceAboutToBeDestroyed) {
            dropDisplay();
            polish();
        }
    }
    return QQuickItem::eventFilter(watched, event);
}

void VideoSurface::setSuspended(bool suspended)
{
    if (m_suspended == suspended)
        return;
    m_suspended = suspended;
    emit suspendedChanged();
    polish();
}

QVariantList VideoSurface::popupRects() const
{
    QVariantList rects;
    for (const QRectF &rect : m_popupRects)
        rects.append(rect);
    return rects;
}

void VideoSurface::setPopupRects(const QVariantList &rects)
{
    QList<QRectF> converted;
    for (const QVariant &rect : rects)
        converted.append(rect.toRectF());
    if (converted == m_popupRects)
        return;
    m_popupRects = converted;
    emit popupRectsChanged();
    polish();
}

void VideoSurface::setShown(bool shown)
{
    if (m_shown == shown)
        return;
    m_shown = shown;
    // Escondida, a janela não precisa ser desenhada: o motor pausa aquele display.
    if (m_display != NoDisplay && m_host)
        m_host->setEnabled(m_display, shown);
    emit activeChanged();
}

void VideoSurface::ensureDisplay(QSize pixelSize)
{
    if (m_display == NoDisplay) {
        m_display = m_host->create(m_native->winId(), pixelSize, VideoTarget::toDisplayTarget(m_target, m_inputId));
        m_lastPixelSize = pixelSize;
        return;
    }
    if (pixelSize != m_lastPixelSize) {
        m_host->resize(m_display, pixelSize);
        m_lastPixelSize = pixelSize;
    }
}

void VideoSurface::releaseDisplay()
{
    dropDisplay();
    if (m_native)
        m_native->removeEventFilter(this);
    m_native.reset();
    m_lastRect = {};
}

void VideoSurface::dropDisplay()
{
    setShown(false);
    if (m_display != NoDisplay) {
        if (m_host)
            m_host->destroy(m_display);
        m_display = NoDisplay;
    }
    m_lastPixelSize = {};
}

void VideoSurface::recreateDisplay()
{
    releaseDisplay();
    polish();
}

QRect VideoSurface::sceneRect() const
{
    return mapRectToScene(boundingRect()).toAlignedRect();
}

bool VideoSurface::shouldShow() const
{
    return m_host && m_host->available() && !m_suspended && m_window && m_window->isVisible() && isVisible()
        && width() > 1 && height() > 1
        && (m_target != VideoTarget::Input || m_inputId != NoInput) && !coveredByPopup();
}

// Só encostar na borda não conta: a janela nativa não cobre o popup.
bool VideoSurface::coveredByPopup() const
{
    const QRectF area = mapRectToScene(boundingRect());
    return std::any_of(m_popupRects.cbegin(), m_popupRects.cend(),
                       [&area](const QRectF &popup) { return area.intersects(popup); });
}

} // namespace fourclip

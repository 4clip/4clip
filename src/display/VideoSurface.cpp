#include "VideoSurface.h"

#include "DisplayHost.h"

#include <QQuickWindow>
#include <QWindow>

namespace take {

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

void VideoSurface::setTarget(Target target)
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
    if (m_target == Target::Input)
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
    polish();
}

void VideoSurface::syncNativeWindow()
{
    if (!shouldShow()) {
        if (m_native)
            m_native->hide();
        return;
    }

    const QRect rect = sceneRect();
    m_lastRect = rect;

    if (!m_native) {
        m_native = std::make_unique<QWindow>(m_window.data());
        m_native->setFlag(Qt::WindowTransparentForInput); // cliques continuam indo para o QML
    }
    m_native->setGeometry(rect);
    m_native->show();

    const QSize pixelSize = rect.size() * m_window->devicePixelRatio();
    ensureDisplay(pixelSize);
}

void VideoSurface::ensureDisplay(QSize pixelSize)
{
    if (m_display == NoDisplay) {
        m_display = m_host->create(m_native->winId(), pixelSize, displayTarget());
        m_lastPixelSize = pixelSize;
        if (m_display != NoDisplay)
            emit activeChanged();
        return;
    }
    if (pixelSize != m_lastPixelSize) {
        m_host->resize(m_display, pixelSize);
        m_lastPixelSize = pixelSize;
    }
}

void VideoSurface::releaseDisplay()
{
    if (m_display != NoDisplay) {
        if (m_host)
            m_host->destroy(m_display);
        m_display = NoDisplay;
        emit activeChanged();
    }
    m_native.reset();
    m_lastRect = {};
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
    return m_host && m_host->available() && m_window && isVisible() && width() > 1 && height() > 1
        && (m_target != Target::Input || m_inputId != NoInput);
}

DisplayTarget VideoSurface::displayTarget() const
{
    switch (m_target) {
    case Target::Preview: return {DisplayTarget::Kind::Preview, NoInput};
    case Target::Program: return {DisplayTarget::Kind::Program, NoInput};
    case Target::Input: return {DisplayTarget::Kind::Input, m_inputId};
    }
    return {};
}

} // namespace take

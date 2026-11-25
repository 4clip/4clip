#include "PageInputArea.h"

#include "BrowserInteractionController.h"

#include <QKeyEvent>
#include <QMouseEvent>
#include <QWheelEvent>

namespace fourclip {

PageInputArea::PageInputArea(QQuickItem *parent)
    : QQuickItem(parent)
{
    setAcceptedMouseButtons(Qt::LeftButton | Qt::MiddleButton | Qt::RightButton);
    setAcceptHoverEvents(true);
}

void PageInputArea::setController(BrowserInteractionController *controller)
{
    if (m_controller == controller)
        return;
    m_controller = controller;
    emit controllerChanged();
}

void PageInputArea::setSurface(VideoTarget::Value surface)
{
    if (m_surface == surface)
        return;
    m_surface = surface;
    emit surfaceChanged();
}

void PageInputArea::setFrameAspect(double aspect)
{
    if (qFuzzyCompare(m_frameAspect, aspect))
        return;
    m_frameAspect = aspect;
    emit frameAspectChanged();
}

// Com o foco aqui, as teclas são da página: nenhum atalho fixo (Shortcut do QML, Esc dos popups)
// fica com elas antes.
bool PageInputArea::event(QEvent *event)
{
    if (event->type() == QEvent::ShortcutOverride) {
        event->accept();
        return true;
    }
    return QQuickItem::event(event);
}

void PageInputArea::mousePressEvent(QMouseEvent *event)
{
    forceActiveFocus(Qt::MouseFocusReason); // o teclado vai para a página clicada
    sendClick(event, false, 1);
}

// O Qt manda apertar, soltar e, no segundo clique, este evento no lugar do segundo apertar.
void PageInputArea::mouseDoubleClickEvent(QMouseEvent *event)
{
    sendClick(event, false, 2);
}

void PageInputArea::mouseReleaseEvent(QMouseEvent *event)
{
    sendClick(event, true, 1);
}

void PageInputArea::mouseMoveEvent(QMouseEvent *event)
{
    sendMove(event->position(), event->modifiers(), event->buttons());
}

void PageInputArea::hoverMoveEvent(QHoverEvent *event)
{
    sendMove(event->position(), event->modifiers(), Qt::NoButton);
}

void PageInputArea::hoverLeaveEvent(QHoverEvent *event)
{
    Q_UNUSED(event)
    if (m_controller)
        m_controller->leave(m_surface);
}

// Trackpad manda pixels; a roda do mouse, oitavos de grau (120 por dente), que o Chromium lê
// como pixels, como no "Interagir" do OBS.
void PageInputArea::wheelEvent(QWheelEvent *event)
{
    const auto pointer = pointerAt(event->position(), event->modifiers(), event->buttons());
    const QPoint delta = event->pixelDelta().isNull() ? event->angleDelta() : event->pixelDelta();
    if (pointer && m_controller)
        m_controller->wheel(m_surface, *pointer, delta);
}

void PageInputArea::keyPressEvent(QKeyEvent *event)
{
    sendKey(event, false);
}

void PageInputArea::keyReleaseEvent(QKeyEvent *event)
{
    sendKey(event, true);
}

void PageInputArea::focusInEvent(QFocusEvent *event)
{
    QQuickItem::focusInEvent(event);
    if (m_controller)
        m_controller->focus(m_surface, true);
}

void PageInputArea::focusOutEvent(QFocusEvent *event)
{
    QQuickItem::focusOutEvent(event);
    if (m_controller)
        m_controller->focus(m_surface, false);
}

std::optional<PagePointer> PageInputArea::pointerAt(QPointF position, Qt::KeyboardModifiers keys,
                                                    Qt::MouseButtons buttons) const
{
    const auto frame = PageInput::framePoint(position, size(), m_frameAspect);
    if (!frame)
        return std::nullopt;
    return PagePointer{*frame, keys, buttons};
}

void PageInputArea::sendClick(QMouseEvent *event, bool released, int clickCount)
{
    const auto pointer = pointerAt(event->position(), event->modifiers(), event->buttons());
    if (pointer && m_controller)
        m_controller->click(m_surface, *pointer, {event->button(), released, clickCount});
}

// Fora do quadro também: o controlador decide (o mouse sai, ou o arrasto segue pela borda).
void PageInputArea::sendMove(QPointF position, Qt::KeyboardModifiers keys, Qt::MouseButtons buttons)
{
    const auto pointer = pointerAt(position, keys, buttons);
    if (pointer && m_controller)
        m_controller->move(m_surface, *pointer);
}

void PageInputArea::sendKey(QKeyEvent *event, bool released)
{
    if (event->key() == Qt::Key_Escape) {
        if (!released)
            emit exitRequested();
        return;
    }
    // No macOS o código da tecla vem em nativeVirtualKey; nativeScanCode fica de reserva.
    const quint32 native = event->nativeVirtualKey() ? event->nativeVirtualKey() : event->nativeScanCode();
    if (m_controller)
        m_controller->key(m_surface, {event->key(), native, event->text(), event->modifiers(), released});
}

} // namespace fourclip

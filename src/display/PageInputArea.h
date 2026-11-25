#pragma once

#include "PageInput.h"
#include "VideoTarget.h"

#include <QPointer>
#include <QQuickItem>
#include <QtQml/qqmlregistration.h>

#include <optional>

namespace fourclip {

class BrowserInteractionController;

// Área por cima do vídeo de uma página (prévia do "Adicionar input", janela Interagir) que leva o
// mouse, a roda e o teclado do operador ao BrowserInteractionController, com a posição em fração
// do quadro (o quadro aparece inteiro no centro, com `frameAspect`; fora dele a fração sai de 0 a
// 1 e o controlador decide). Ganha o foco no clique e, com ele, fica com todas as teclas (nenhum
// atalho do switcher nem do diálogo as pega antes). Esc nunca vai para a página: vira
// `exitRequested`, e quem está em volta decide (a janela Interagir sai do modo; a prévia devolve
// o foco ao diálogo, e um segundo Esc o fecha). Desligada (enabled: false), não recebe nada. A
// VideoSurface deixa os cliques passarem para o QML, então a área funciona também por cima do
// vídeo nativo.
class PageInputArea : public QQuickItem
{
    Q_OBJECT
    QML_ELEMENT
    Q_MOC_INCLUDE("BrowserInteractionController.h")

    Q_PROPERTY(fourclip::BrowserInteractionController *controller READ controller WRITE setController NOTIFY
                   controllerChanged)
    Q_PROPERTY(fourclip::VideoTarget::Value surface READ surface WRITE setSurface NOTIFY surfaceChanged)
    // Largura / altura do quadro desenhado (a miniatura é sempre 16:9; o vídeo nativo segue o
    // formato do projeto).
    Q_PROPERTY(double frameAspect READ frameAspect WRITE setFrameAspect NOTIFY frameAspectChanged)

public:
    explicit PageInputArea(QQuickItem *parent = nullptr);

    BrowserInteractionController *controller() const { return m_controller; }
    void setController(BrowserInteractionController *controller);
    VideoTarget::Value surface() const { return m_surface; }
    void setSurface(VideoTarget::Value surface);
    double frameAspect() const { return m_frameAspect; }
    void setFrameAspect(double aspect);

signals:
    void controllerChanged();
    void surfaceChanged();
    void frameAspectChanged();
    void exitRequested();

protected:
    bool event(QEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseDoubleClickEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void hoverMoveEvent(QHoverEvent *event) override;
    void hoverLeaveEvent(QHoverEvent *event) override;
    void wheelEvent(QWheelEvent *event) override;
    void keyPressEvent(QKeyEvent *event) override;
    void keyReleaseEvent(QKeyEvent *event) override;
    void focusInEvent(QFocusEvent *event) override;
    void focusOutEvent(QFocusEvent *event) override;

private:
    std::optional<PagePointer> pointerAt(QPointF position, Qt::KeyboardModifiers keys, Qt::MouseButtons buttons) const;
    void sendClick(QMouseEvent *event, bool released, int clickCount);
    void sendMove(QPointF position, Qt::KeyboardModifiers keys, Qt::MouseButtons buttons);
    void sendKey(QKeyEvent *event, bool released);

    QPointer<BrowserInteractionController> m_controller;
    VideoTarget::Value m_surface = VideoTarget::Draft;
    double m_frameAspect = 16.0 / 9.0;
};

} // namespace fourclip

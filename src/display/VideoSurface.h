#pragma once

#include "Engine.h"
#include "VideoTarget.h"

#include <QList>
#include <QPointer>
#include <QQuickItem>
#include <QRect>
#include <QVariantList>
#include <QtQml/qqmlregistration.h>

#include <memory>

class QWindow;

namespace fourclip {

class DisplayHost;

// Área do QML onde o motor desenha vídeo de verdade.
//
// O motor (libobs) desenha numa janela nativa; este item mantém uma janela filha da
// janela do QML exatamente sobre a sua área. Sem `host` disponível (motor simulado),
// o item não faz nada e o QML mostra o placeholder que estiver por baixo.
//
// Limitação: por ser nativa, a janela fica por cima de qualquer coisa que o QML desenhe
// na mesma área, inclusive diálogos. Por isso ela é suspensa enquanto houver diálogo modal
// aberto (`suspended`, ModalState) ou um popup por cima dela (`popupRects`), e o QML mostra a
// miniatura no lugar. Selos e overlays sobre o vídeo devem ser compostos pelo motor.
//
// Cuidado com a ordem: o motor desenha na janela nativa numa thread própria. O display do
// motor sempre sai ANTES da janela nativa sumir, inclusive quando quem a destrói é o Qt
// (janela de cima fechada, saída de tela cheia): ver eventFilter.
class VideoSurface : public QQuickItem
{
    Q_OBJECT
    QML_ELEMENT
    Q_MOC_INCLUDE("DisplayHost.h")

    Q_PROPERTY(fourclip::DisplayHost *host READ host WRITE setHost NOTIFY hostChanged)
    Q_PROPERTY(fourclip::VideoTarget::Value target READ target WRITE setTarget NOTIFY targetChanged)
    Q_PROPERTY(int inputId READ inputId WRITE setInputId NOTIFY inputIdChanged)
    // true quando a janela nativa está visível e o motor desenhando nela.
    Q_PROPERTY(bool active READ active NOTIFY activeChanged)
    // Esconde a janela nativa sem destruí-la (ex.: diálogo aberto por cima). Ver ModalState.
    Q_PROPERTY(bool suspended READ suspended WRITE setSuspended NOTIFY suspendedChanged)
    // Retângulos, na cena, dos popups abertos (menus, popovers, listas, o painel de
    // propriedades): a janela nativa só some se um deles cruza a área dela. Um menu do cartão
    // longe dos monitores não derruba o vídeo deles (ModalState.popupRects).
    Q_PROPERTY(QVariantList popupRects READ popupRects WRITE setPopupRects NOTIFY popupRectsChanged)

public:
    explicit VideoSurface(QQuickItem *parent = nullptr);
    ~VideoSurface() override;

    DisplayHost *host() const { return m_host; }
    void setHost(DisplayHost *host);
    VideoTarget::Value target() const { return m_target; }
    void setTarget(VideoTarget::Value target);
    int inputId() const { return m_inputId; }
    void setInputId(int inputId);
    bool active() const { return m_shown && m_display != NoDisplay; }
    bool suspended() const { return m_suspended; }
    void setSuspended(bool suspended);
    QVariantList popupRects() const;
    void setPopupRects(const QVariantList &rects);

signals:
    void hostChanged();
    void targetChanged();
    void inputIdChanged();
    void activeChanged();
    void suspendedChanged();
    void popupRectsChanged();

protected:
    void itemChange(ItemChange change, const ItemChangeData &value) override;
    void geometryChange(const QRectF &newGeometry, const QRectF &oldGeometry) override;
    void updatePolish() override;
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    void attachToWindow(QQuickWindow *window);
    void syncNativeWindow();
    void ensureDisplay(QSize pixelSize);
    void releaseDisplay();
    void dropDisplay();
    void recreateDisplay();
    QRect sceneRect() const;
    bool shouldShow() const;
    bool coveredByPopup() const;
    void setShown(bool shown);

    QPointer<DisplayHost> m_host;
    VideoTarget::Value m_target = VideoTarget::Program;
    int m_inputId = NoInput;

    QPointer<QQuickWindow> m_window;
    std::unique_ptr<QWindow> m_native;
    DisplayId m_display = NoDisplay;
    QRect m_lastRect;
    QSize m_lastPixelSize;
    bool m_shown = false;
    bool m_suspended = false;
    QList<QRectF> m_popupRects;
};

} // namespace fourclip

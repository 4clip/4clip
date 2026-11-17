#pragma once

#include "Engine.h"

#include <QPointer>
#include <QQuickItem>
#include <QRect>
#include <QtQml/qqmlregistration.h>

#include <memory>

class QWindow;

namespace take {

class DisplayHost;

// Área do QML onde o motor desenha vídeo de verdade.
//
// O motor (libobs) desenha numa janela nativa; este item mantém uma janela filha da
// janela do QML exatamente sobre a sua área. Sem `host` disponível (motor simulado),
// o item não faz nada e o QML mostra o placeholder que estiver por baixo.
//
// Limitação: por ser nativa, a janela fica por cima de qualquer coisa que o QML desenhe
// na mesma área. Selos e overlays sobre o vídeo devem ser compostos pelo motor.
class VideoSurface : public QQuickItem
{
    Q_OBJECT
    QML_ELEMENT
    Q_MOC_INCLUDE("DisplayHost.h")

    Q_PROPERTY(DisplayHost *host READ host WRITE setHost NOTIFY hostChanged)
    Q_PROPERTY(Target target READ target WRITE setTarget NOTIFY targetChanged)
    Q_PROPERTY(int inputId READ inputId WRITE setInputId NOTIFY inputIdChanged)
    Q_PROPERTY(bool active READ active NOTIFY activeChanged)

public:
    enum class Target { Preview, Program, Input };
    Q_ENUM(Target)

    explicit VideoSurface(QQuickItem *parent = nullptr);
    ~VideoSurface() override;

    DisplayHost *host() const { return m_host; }
    void setHost(DisplayHost *host);
    Target target() const { return m_target; }
    void setTarget(Target target);
    int inputId() const { return m_inputId; }
    void setInputId(int inputId);
    bool active() const { return m_display != NoDisplay; }

signals:
    void hostChanged();
    void targetChanged();
    void inputIdChanged();
    void activeChanged();

protected:
    void itemChange(ItemChange change, const ItemChangeData &value) override;
    void geometryChange(const QRectF &newGeometry, const QRectF &oldGeometry) override;
    void updatePolish() override;

private:
    void attachToWindow(QQuickWindow *window);
    void syncNativeWindow();
    void ensureDisplay(QSize pixelSize);
    void releaseDisplay();
    void recreateDisplay();
    QRect sceneRect() const;
    bool shouldShow() const;
    DisplayTarget displayTarget() const;

    QPointer<DisplayHost> m_host;
    Target m_target = Target::Program;
    int m_inputId = NoInput;

    QPointer<QQuickWindow> m_window;
    std::unique_ptr<QWindow> m_native;
    DisplayId m_display = NoDisplay;
    QRect m_lastRect;
    QSize m_lastPixelSize;
};

} // namespace take

#pragma once

#include "Engine.h"

#include <QObject>
#include <QPointer>
#include <QtQml/qqmlregistration.h>

namespace fourclip {

// Porta de entrada das superfícies de vídeo para o motor. O QML só repassa este
// objeto (App.displays) para os VideoSurface; quem conversa com o motor é o C++.
class DisplayHost : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("Criado pelo App")

    // false com motores que não desenham vídeo: a interface mostra placeholders.
    Q_PROPERTY(bool available READ available CONSTANT)

public:
    // Native: só há onde desenhar com janelas nativas de verdade (não no offscreen).
    // AnyPlatform: para testes, que rodam no offscreen com um motor falso.
    enum class Windows { Native, AnyPlatform };

    explicit DisplayHost(Engine *engine, QObject *parent = nullptr, Windows windows = Windows::Native);

    bool available() const;

    DisplayId create(WId nativeView, QSize pixelSize, DisplayTarget target);
    void resize(DisplayId display, QSize pixelSize);
    void destroy(DisplayId display);
    void setEnabled(DisplayId display, bool enabled);

private:
    QPointer<Engine> m_engine;
    Windows m_windows = Windows::Native;
};

} // namespace fourclip

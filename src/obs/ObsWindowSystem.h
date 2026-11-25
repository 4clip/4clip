#pragma once

#include <QSize>
#include <qwindowdefs.h>

#include <obs.h>

namespace fourclip {

// O que a libobs precisa saber do sistema de janelas para desenhar nas janelas do Qt. No macOS
// basta a NSView; no Linux a libobs desenha por EGL no X11 e precisa da mesma conexão com o
// servidor X que o Qt usa. Wayland puro ainda não: lá o 4clip abre pelo XWayland.
namespace ObsWindowSystem {

// Antes do QGuiApplication: escolhe a plataforma do Qt em que a libobs sabe desenhar (Linux: xcb,
// se o usuário não pediu outra em QT_QPA_PLATFORM). Nada faz nos outros sistemas.
void chooseQtPlatform();

// Depois do QGuiApplication e antes de obs_startup: passa à libobs a conexão do Qt com o sistema
// de janelas.
void attach();

// Dados para obs_display_create desenhar na janela nativa `nativeView`.
gs_init_data displayData(WId nativeView, QSize pixelSize);

} // namespace ObsWindowSystem
} // namespace fourclip

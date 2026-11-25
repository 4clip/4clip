// Compilado como Objective-C++ no macOS: gs_window guarda a NSView como `id`.
#include "ObsWindowSystem.h"

#include <QGuiApplication>

#include <algorithm>

#if defined(__linux__)
#include <obs-nix-platform.h>
#endif

namespace fourclip::ObsWindowSystem {

void chooseQtPlatform()
{
#if defined(__linux__)
    if (!qEnvironmentVariableIsSet("QT_QPA_PLATFORM"))
        qputenv("QT_QPA_PLATFORM", "xcb");
#endif
}

void attach()
{
#if defined(__linux__)
    obs_set_nix_platform(OBS_NIX_PLATFORM_X11_EGL);
    // Sem o xcb (offscreen, nos testes e no CI) a libobs abre a própria conexão pelo DISPLAY.
#if QT_CONFIG(xcb)
    auto *x11 = qGuiApp->nativeInterface<QNativeInterface::QX11Application>();
    if (x11)
        obs_set_nix_platform_display(x11->display());
#endif
#endif
}

gs_init_data displayData(WId nativeView, QSize pixelSize)
{
    gs_init_data data = {};
#if defined(__APPLE__)
    data.window.view = (id)reinterpret_cast<void *>(nativeView);
#elif defined(_WIN32)
    data.window.hwnd = reinterpret_cast<void *>(nativeView);
#elif defined(__linux__)
    data.window.id = static_cast<uint32_t>(nativeView);
    data.window.display = obs_get_nix_platform_display();
#endif
    data.cx = static_cast<uint32_t>(std::max(1, pixelSize.width()));
    data.cy = static_cast<uint32_t>(std::max(1, pixelSize.height()));
    data.format = GS_BGRA;
    data.zsformat = GS_ZS_NONE;
    return data;
}

} // namespace fourclip::ObsWindowSystem

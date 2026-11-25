#include "DisplayHost.h"

#include <QGuiApplication>

namespace fourclip {

DisplayHost::DisplayHost(Engine *engine, QObject *parent, Windows windows)
    : QObject(parent)
    , m_engine(engine)
    , m_windows(windows)
{
    Q_ASSERT(engine);
}

bool DisplayHost::available() const
{
    // Sem janelas nativas de verdade (QT_QPA_PLATFORM=offscreen, testes, capturas) não
    // há onde o motor desenhar.
    static const bool hasNativeWindows = QGuiApplication::platformName() != QLatin1String("offscreen");
    const bool platformOk = hasNativeWindows || m_windows == Windows::AnyPlatform;
    return platformOk && m_engine && m_engine->supportsDisplays();
}

DisplayId DisplayHost::create(WId nativeView, QSize pixelSize, DisplayTarget target)
{
    return available() ? m_engine->createDisplay(nativeView, pixelSize, target) : NoDisplay;
}

void DisplayHost::resize(DisplayId display, QSize pixelSize)
{
    if (m_engine && display != NoDisplay)
        m_engine->resizeDisplay(display, pixelSize);
}

void DisplayHost::setEnabled(DisplayId display, bool enabled)
{
    if (m_engine && display != NoDisplay)
        m_engine->setDisplayEnabled(display, enabled);
}

void DisplayHost::destroy(DisplayId display)
{
    if (m_engine && display != NoDisplay)
        m_engine->destroyDisplay(display);
}

} // namespace fourclip

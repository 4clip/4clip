#include "QtScreenList.h"

#include <QGuiApplication>
#include <QScreen>
#include <QSet>
#include <QWindow>

#include <cmath>

namespace fourclip {

namespace {

// Nome + número de série distingue dois monitores iguais; sem série, a ordem desempata.
QString stableId(const QScreen *screen, QSet<QString> *used)
{
    const QString serial = screen->serialNumber();
    QString id = serial.isEmpty() ? screen->name() : QStringLiteral("%1#%2").arg(screen->name(), serial);
    const QString base = id;
    for (int n = 2; used->contains(id); ++n)
        id = QStringLiteral("%1~%2").arg(base).arg(n);
    used->insert(id);
    return id;
}

QString displayName(const QScreen *screen)
{
    const QString model = screen->model().trimmed();
    return model.isEmpty() ? screen->name() : model;
}

} // namespace

QtScreenList::QtScreenList(QObject *parent)
    : ScreenList(parent)
{
    connect(qGuiApp, &QGuiApplication::screenAdded, this, [this](QScreen *screen) {
        watch(screen);
        emit changed();
    });
    connect(qGuiApp, &QGuiApplication::screenRemoved, this, &ScreenList::changed);
    connect(qGuiApp, &QGuiApplication::primaryScreenChanged, this, &ScreenList::changed);
    connect(qGuiApp, &QGuiApplication::focusWindowChanged, this, &QtScreenList::adoptMainWindow);
    for (QScreen *screen : QGuiApplication::screens())
        watch(screen);
    adoptMainWindow(QGuiApplication::focusWindow());
}

QList<ScreenInfo> QtScreenList::screens() const
{
    QList<ScreenInfo> list;
    QSet<QString> used;
    const QScreen *primary = operatorScreen();
    for (const QScreen *screen : QGuiApplication::screens()) {
        const QSize pixels = screen->size() * screen->devicePixelRatio();
        list.append({stableId(screen, &used), displayName(screen), pixels.width(), pixels.height(),
                     int(std::lround(screen->refreshRate())), screen == primary});
    }
    return list;
}

void QtScreenList::adoptMainWindow(QWindow *focused)
{
    while (focused && focused->transientParent())
        focused = focused->transientParent();
    if (m_mainWindow || !focused || focused->flags().testFlag(Qt::FramelessWindowHint))
        return;
    m_mainWindow = focused;
    connect(focused, &QWindow::screenChanged, this, &ScreenList::changed);
    if (focused->screen() != QGuiApplication::primaryScreen())
        emit changed();
}

const QScreen *QtScreenList::operatorScreen() const
{
    const QScreen *screen = m_mainWindow ? m_mainWindow->screen() : nullptr;
    return screen ? screen : QGuiApplication::primaryScreen();
}

void QtScreenList::watch(QScreen *screen)
{
    connect(screen, &QScreen::geometryChanged, this, &ScreenList::changed);
    connect(screen, &QScreen::refreshRateChanged, this, &ScreenList::changed);
}

} // namespace fourclip

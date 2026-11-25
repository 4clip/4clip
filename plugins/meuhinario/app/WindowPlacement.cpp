#include "WindowPlacement.h"

#include <QGuiApplication>
#include <QJsonObject>
#include <QScreen>
#include <QWindow>

#include <algorithm>

namespace fourclip::meuhinario {

namespace {

const QString X = QStringLiteral("x");
const QString Y = QStringLiteral("y");
const QString Width = QStringLiteral("width");
const QString Height = QStringLiteral("height");

} // namespace

WindowPlacement::WindowPlacement(const QString &path, QObject *parent)
    : QObject(parent)
    , m_file(path)
{
}

QRect WindowPlacement::restore(const QSize &size, const QRect &screenArea) const
{
    const std::optional<QJsonObject> saved = m_file.read();
    if (saved) {
        const QRect rect(saved->value(X).toInt(), saved->value(Y).toInt(), saved->value(Width).toInt(),
                         saved->value(Height).toInt());
        if (fits(rect, screenArea))
            return rect;
    }
    return centered(size, screenArea);
}

QRect WindowPlacement::restoreNear(QObject *hostWindow, const QSize &size) const
{
    return restore(size, areaOf(qobject_cast<QWindow *>(hostWindow)));
}

void WindowPlacement::save(const QRect &rect) const
{
    if (!rect.isValid())
        return;
    m_file.write(QJsonObject{{X, rect.x()}, {Y, rect.y()}, {Width, rect.width()}, {Height, rect.height()}});
}

// Centrada na área; maior que ela, encostada no canto de cima à esquerda.
QRect WindowPlacement::centered(const QSize &size, const QRect &screenArea)
{
    const int x = screenArea.x() + std::max(0, (screenArea.width() - size.width()) / 2);
    const int y = screenArea.y() + std::max(0, (screenArea.height() - size.height()) / 2);
    return {QPoint(x, y), size};
}

QRect WindowPlacement::areaOf(const QWindow *window)
{
    const QScreen *screen = window && window->screen() ? window->screen() : QGuiApplication::primaryScreen();
    return screen ? screen->availableGeometry() : QRect();
}

bool WindowPlacement::fits(const QRect &rect, const QRect &screenArea)
{
    if (rect.width() < MinimumSize.width() || rect.height() < MinimumSize.height())
        return false;
    return screenArea.contains(rect.center());
}

} // namespace fourclip::meuhinario

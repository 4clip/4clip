#include "WindowPlacement.h"

#include <QGuiApplication>
#include <QJsonObject>
#include <QScreen>

namespace take::meuhinario {

namespace {

const QString X = QStringLiteral("x");
const QString Y = QStringLiteral("y");
const QString Width = QStringLiteral("width");
const QString Height = QStringLiteral("height");

} // namespace

WindowPlacement::WindowPlacement(const QString &path, ScreenAreas screens, QObject *parent)
    : QObject(parent)
    , m_file(path)
    , m_screens(std::move(screens))
{
}

QList<QRect> WindowPlacement::connectedScreenAreas()
{
    QList<QRect> areas;
    const QList<QScreen *> screens = QGuiApplication::screens();
    for (const QScreen *screen : screens)
        areas.append(screen->availableGeometry());
    return areas;
}

QRect WindowPlacement::restore(const QRect &fallback) const
{
    const std::optional<QJsonObject> saved = m_file.read();
    if (!saved)
        return fallback;
    const QRect rect(saved->value(X).toInt(), saved->value(Y).toInt(), saved->value(Width).toInt(),
                     saved->value(Height).toInt());
    return fits(rect) ? rect : fallback;
}

void WindowPlacement::save(const QRect &rect) const
{
    if (!rect.isValid())
        return;
    m_file.write(QJsonObject{{X, rect.x()}, {Y, rect.y()}, {Width, rect.width()}, {Height, rect.height()}});
}

// Tamanho mínimo e o centro numa tela ligada: um monitor desligado não esconde a janela.
bool WindowPlacement::fits(const QRect &rect) const
{
    if (rect.width() < MinimumSize.width() || rect.height() < MinimumSize.height())
        return false;
    const QList<QRect> areas = m_screens ? m_screens() : QList<QRect>{};
    for (const QRect &area : areas) {
        if (area.contains(rect.center()))
            return true;
    }
    return false;
}

} // namespace take::meuhinario

#pragma once

#include "TransportAliases.h"

#include <QList>
#include <QObject>
#include <QRect>
#include <QSize>

#include <functional>

namespace take::meuhinario {

// Posição e tamanho da janela Hinário neste computador, em <storagePath>/window.json (nunca no
// preset). Só devolve o retângulo salvo se ele ainda cabe numa tela ligada e respeita o tamanho
// mínimo da janela; senão, quem chama recebe o padrão que passou.
class WindowPlacement : public QObject
{
    Q_OBJECT

public:
    // As áreas úteis das telas ligadas (availableGeometry); trocada nos testes.
    using ScreenAreas = std::function<QList<QRect>()>;

    // O mesmo minimumWidth/minimumHeight de HymnalWindow.qml.
    static constexpr QSize MinimumSize{860, 520};

    WindowPlacement(const QString &path, ScreenAreas screens, QObject *parent = nullptr);
    // As telas de QGuiApplication::screens().
    static QList<QRect> connectedScreenAreas();

    Q_INVOKABLE QRect restore(const QRect &fallback) const;
    Q_INVOKABLE void save(const QRect &rect) const;

private:
    bool fits(const QRect &rect) const;

    JsonFile m_file;
    ScreenAreas m_screens;
};

} // namespace take::meuhinario

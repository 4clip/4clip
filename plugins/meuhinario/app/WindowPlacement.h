#pragma once

#include "TransportAliases.h"

#include <QObject>
#include <QRect>
#include <QSize>

class QWindow;

namespace fourclip::meuhinario {

// Posição e tamanho da janela Hinário neste computador, em <storagePath>/window.json (nunca no
// preset). A janela abre na tela da janela principal do 4clip: o retângulo salvo só volta se o
// centro dele cai nessa tela e se respeita o tamanho mínimo; senão, a janela abre centrada nela.
// Assim um monitor que virou a saída do telão (ou foi desligado) nunca recebe a janela.
class WindowPlacement : public QObject
{
    Q_OBJECT

public:
    // O mesmo minimumWidth/minimumHeight de HymnalWindow.qml.
    static constexpr QSize MinimumSize{860, 520};

    explicit WindowPlacement(const QString &path, QObject *parent = nullptr);

    // `size`: o tamanho padrão da janela; `screenArea`: a área útil da tela da janela principal.
    QRect restore(const QSize &size, const QRect &screenArea) const;
    // Pelo QML: a tela de `hostWindow` (a janela principal; sem ela, a tela principal).
    Q_INVOKABLE QRect restoreNear(QObject *hostWindow, const QSize &size) const;
    Q_INVOKABLE void save(const QRect &rect) const;

    static QRect centered(const QSize &size, const QRect &screenArea);

private:
    static QRect areaOf(const QWindow *window);
    static bool fits(const QRect &rect, const QRect &screenArea);

    JsonFile m_file;
};

} // namespace fourclip::meuhinario

#pragma once

#include <QObject>

#include <memory>
#include <optional>

namespace fourclip {

// Porta para o esquema de cores do sistema (claro ou escuro), que o tema "Do sistema" segue.
// No app: StyleHintsColorScheme (QStyleHints, muda junto com o macOS); nos testes, um falso.
class SystemColorScheme : public QObject
{
    Q_OBJECT

public:
    using QObject::QObject;

    // true quando o sistema está claro. Sistema que não diz nada conta como escuro.
    virtual bool light() const = 0;
    // Moldura da janela e diálogos nativos (arquivo, pasta) no tema do 4clip: claros (true),
    // escuros (false) ou como o sistema (nullopt, o "Do sistema").
    virtual void applyToNativeUi(std::optional<bool> light) = 0;

signals:
    void changed();
};

// A do sistema, lida de QGuiApplication::styleHints().
std::unique_ptr<SystemColorScheme> makeSystemColorScheme();

} // namespace fourclip

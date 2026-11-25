#pragma once

#include <QObject>

class QKeyEvent;

namespace fourclip {

class ShortcutController;

// Filtro de teclas da aplicação inteira: transforma cada tecla em texto portável ("Ctrl+1",
// "Space") e entrega ao ShortcutController. Deixa passar o que é de outro dono: tudo o que vai a
// uma página com foco (PageInputArea), digitação em campos de texto, Espaço/Enter num botão com
// foco, repetição de tecla segurada e modificadores sozinhos.
class ShortcutKeyFilter : public QObject
{
    Q_OBJECT

public:
    explicit ShortcutKeyFilter(ShortcutController *shortcuts, QObject *parent = nullptr);

    // Texto portável da tecla (sem o modificador do teclado numérico); vazio se for só
    // modificador ou repetição.
    static QString keysOf(const QKeyEvent &event);

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    static bool focusOwnsKey(const QString &keys);
    static bool hasKeyboardFocus(const QObject *focus);
    static bool insidePopup(const QObject *focus);

    ShortcutController *m_shortcuts = nullptr;
};

} // namespace fourclip

#include "ShortcutKeyFilter.h"

#include "ShortcutController.h"

#include <QGuiApplication>
#include <QKeyEvent>
#include <QKeySequence>
#include <QWindow>

namespace fourclip {

namespace {

bool isModifierOnly(int key)
{
    switch (key) {
    case Qt::Key_Shift:
    case Qt::Key_Control:
    case Qt::Key_Meta:
    case Qt::Key_Alt:
    case Qt::Key_AltGr:
    case Qt::Key_CapsLock:
    case Qt::Key_unknown:
        return true;
    default:
        return false;
    }
}

const QStringList NavigationKeys{QStringLiteral("Space"), QStringLiteral("Return"), QStringLiteral("Enter"),
                                 QStringLiteral("Up"),    QStringLiteral("Down"),   QStringLiteral("Left"),
                                 QStringLiteral("Right"), QStringLiteral("Esc"),    QStringLiteral("Tab")};

bool isShiftedSymbol(int key)
{
    const bool printable = key > Qt::Key_Space && key <= Qt::Key_AsciiTilde;
    const bool letterOrDigit = (key >= Qt::Key_A && key <= Qt::Key_Z) || (key >= Qt::Key_0 && key <= Qt::Key_9);
    return printable && !letterOrDigit;
}

} // namespace

ShortcutKeyFilter::ShortcutKeyFilter(ShortcutController *shortcuts, QObject *parent)
    : QObject(parent)
    , m_shortcuts(shortcuts)
{
    Q_ASSERT(shortcuts);
}

QString ShortcutKeyFilter::keysOf(const QKeyEvent &event)
{
    if (event.isAutoRepeat() || isModifierOnly(event.key()))
        return {};
    // "1" do teclado numérico vale o mesmo que o "1" de cima.
    Qt::KeyboardModifiers modifiers = event.modifiers() & ~Qt::KeypadModifier;
    // Símbolo que já depende do Shift ("?", "!"): o Shift faz parte da tecla, não do atalho.
    if (isShiftedSymbol(event.key()))
        modifiers &= ~Qt::ShiftModifier;
    // Backtab chega para Shift+Tab (mantém o Tab); o Enter do teclado numérico vale o Return.
    int key = event.key();
    if (key == Qt::Key_Backtab)
        key = Qt::Key_Tab;
    else if (key == Qt::Key_Enter)
        key = Qt::Key_Return;
    return QKeySequence(QKeyCombination(modifiers, Qt::Key(key))).toString(QKeySequence::PortableText);
}

bool ShortcutKeyFilter::eventFilter(QObject *watched, QEvent *event)
{
    const bool press = event->type() == QEvent::KeyPress;
    // ShortcutOverride vem antes do KeyPress e decide se os atalhos fixos (Shortcut do QML, Esc
    // dos popups) ficam com a tecla. Aceitá-lo traz a tecla como KeyPress até aqui.
    const bool override = event->type() == QEvent::ShortcutOverride;
    // O KeyPress chega primeiro na janela e depois nos itens: olhar só a janela evita tratar a
    // mesma tecla várias vezes. O ShortcutOverride vai para o item com foco; aceitar de novo
    // não muda nada.
    if (!(press && qobject_cast<QWindow *>(watched)) && !override)
        return false;
    const QString keys = keysOf(*static_cast<QKeyEvent *>(event));
    if (keys.isEmpty())
        return false;
    // Gravando: toda tecla é do gravador, até as de um campo com foco.
    if (!m_shortcuts->recording() && focusOwnsKey(keys))
        return false;
    if (override) {
        if (!m_shortcuts->wants(keys))
            return false;
        event->accept();
        return true;
    }
    return m_shortcuts->handleKey(keys);
}

// Página com foco (PageInputArea: prévia interativa, modo Interagir) fica com todas as teclas, até
// as com Cmd (copiar e colar são da página): digitar nela nunca corta nem manda nada ao ar.
// Campos de texto ficam com as teclas sem Ctrl/Cmd. Um controle com foco de teclado (Tab) ou um
// popup aberto (lista de escolha) fica com as teclas de navegação: Espaço, Enter, setas, Esc e Tab.
// Foco que veio de um clique (fader, lista fechada) não segura nada.
bool ShortcutKeyFilter::focusOwnsKey(const QString &keys)
{
    const QObject *focus = QGuiApplication::focusObject();
    if (!focus)
        return false;
    if (focus->inherits("fourclip::PageInputArea"))
        return true;
    const bool withCommand = keys.contains(QLatin1String("Ctrl+")) || keys.contains(QLatin1String("Meta+"));
    if (focus->inherits("QQuickTextInput") || focus->inherits("QQuickTextEdit"))
        return !withCommand;
    if (withCommand || !NavigationKeys.contains(keys))
        return false;
    return hasKeyboardFocus(focus) || insidePopup(focus);
}

bool ShortcutKeyFilter::hasKeyboardFocus(const QObject *focus)
{
    // Controles do Qt Quick Controls dizem se o foco veio do teclado; itens comuns (T-bar) só
    // ganham foco pelo Tab.
    const QVariant visualFocus = focus->property("visualFocus");
    return visualFocus.isValid() ? visualFocus.toBool() : focus->property("activeFocusOnTab").toBool();
}

bool ShortcutKeyFilter::insidePopup(const QObject *focus)
{
    for (const QObject *item = focus; item; item = item->property("parent").value<QObject *>()) {
        if (item->inherits("QQuickPopupItem"))
            return true;
    }
    return false;
}

} // namespace fourclip

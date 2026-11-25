import QtQuick
import QtQuick.Controls.Basic

// Campo de texto do 4clip (fundo escuro, borda clara no foco).
TextField {
    id: control

    property bool mono: false

    implicitHeight: 36
    leftPadding: 10
    rightPadding: 10
    color: Theme.text
    placeholderTextColor: Theme.textTertiary
    selectionColor: Theme.accent
    selectedTextColor: Theme.textOnPrimary
    selectByMouse: true
    font.family: mono ? Theme.mono : Theme.sans
    font.pixelSize: 13
    // Esc sai do campo: as teclas voltam a ser atalhos do switcher.
    Keys.onEscapePressed: event => {
        focus = false
        event.accepted = false
    }

    background: Rectangle {
        radius: 7
        color: Theme.field
        border.color: control.activeFocus ? Theme.accentText : Theme.fieldBorder
        border.width: control.activeFocus ? 2 : 1
    }
}

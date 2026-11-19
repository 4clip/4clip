import QtQuick
import QtQuick.Controls.Basic

// Interruptor pequeno do cabeçalho do bloco ("avançar sozinho").
Switch {
    id: toggle

    padding: 0
    spacing: 0
    implicitWidth: 30
    implicitHeight: 18
    hoverEnabled: true
    ToolTip.visible: hovered
    ToolTip.delay: 500
    ToolTip.text: qsTr("Avançar sozinho: quando a mídia de um item termina, o próximo do bloco vai ao ar")

    indicator: Rectangle {
        implicitWidth: 30
        implicitHeight: 18
        radius: 9
        color: toggle.checked ? Theme.accent : Theme.fieldBorder
        border.color: toggle.visualFocus ? Theme.accentText : "transparent"
        border.width: 2

        Rectangle {
            width: 12
            height: 12
            radius: 6
            y: 3
            x: toggle.checked ? parent.width - width - 3 : 3
            color: Theme.switchKnob
            Behavior on x { NumberAnimation { duration: 120 } }
        }
    }
    contentItem: Item {}
}

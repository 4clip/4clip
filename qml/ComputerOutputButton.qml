import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

// "Aqui" na faixa do Master: o som tocando neste computador. O clique não desliga direto (para
// não cortar o som da igreja por engano): abre o popover com o interruptor e a saída.
TButton {
    id: button

    readonly property bool on: App.computerOutput.enabled

    implicitHeight: 26
    leftPadding: 2
    rightPadding: 2
    textSize: 11
    enabled: App.computerOutput.available
    fill: on ? Theme.button : "transparent"
    stroke: Theme.fieldBorder
    ink: on ? Theme.textButton : Theme.textTertiary
    Accessible.name: on ? qsTr("Som neste computador: ligado, %1").arg(App.computerOutput.playingOn)
                        : qsTr("Som neste computador: desligado")
    ToolTip.visible: hovered
    ToolTip.delay: 500
    ToolTip.text: !App.computerOutput.available ? qsTr("Nenhuma saída de som encontrada neste computador")
                                                : Accessible.name
    onClicked: popover.open()

    contentItem: RowLayout {
        spacing: 3
        Item { Layout.fillWidth: true }
        LineIcon {
            size: 12
            color: button.on ? Theme.accent : Theme.textTertiary
            // Alto-falante; desligado, cortado.
            path: button.on ? "M4 9v6h4l5 4V5L8 9zM16 9a4 4 0 0 1 0 6"
                            : "M4 9v6h4l5 4V5L8 9zM16 9l5 6M21 9l-5 6"
        }
        Text {
            text: qsTr("Aqui")
            color: button.ink
            font.family: Theme.sans
            font.pixelSize: 11
            font.weight: Font.DemiBold
        }
        Item { Layout.fillWidth: true }
    }

    ComputerOutputPopover {
        id: popover
        x: button.width + 8
        y: button.height - height
    }
}

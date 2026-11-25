pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Layouts

import FourclipUi

// Uma linha da tabela de roteamento: um canal do mixer e uma célula por mixagem. A faixa do
// Master não tem linha (ela é a soma). Células de bus desligado ficam apagadas e sem clique.
Rectangle {
    id: row

    required property int index
    required property string name
    required property int mixes
    required property bool isMaster
    required property AudioSettingsController audio
    required property var columns // ["M", "A".."E"]

    visible: !isMaster
    implicitHeight: isMaster ? 0 : 44
    color: "transparent"

    Rectangle {
        anchors.top: parent.top
        width: parent.width
        height: 1
        color: Theme.cardBorder
    }

    RowLayout {
        anchors.fill: parent
        anchors.leftMargin: 12
        anchors.rightMargin: 12
        spacing: 8

        Text {
            Layout.fillWidth: true
            text: row.name
            color: Theme.text
            font.family: Theme.sans
            font.pixelSize: 13
            font.weight: Font.DemiBold
            elide: Text.ElideRight
        }

        Repeater {
            model: row.columns

            Item {
                id: cell

                required property string modelData
                required property int index
                readonly property bool usable: index === 0 || row.audio.buses[index - 1].active
                readonly property bool routed: (row.mixes & (1 << index)) !== 0

                Layout.preferredWidth: 72
                Layout.preferredHeight: 36

                // Mockup: 40×32; 36 de altura para o alvo mínimo do 4clip.
                TButton {
                    anchors.centerIn: parent
                    width: 40
                    implicitHeight: 36
                    leftPadding: 0
                    rightPadding: 0
                    textSize: 11
                    enabled: cell.usable
                    opacity: cell.usable ? 1 : 0.45
                    text: cell.routed ? cell.modelData : ""
                    fill: !cell.routed ? Theme.field : (cell.index === 0 ? Theme.previewLabel : Theme.selected)
                    stroke: !cell.routed ? Theme.fieldBorder : (cell.index === 0 ? Theme.preview : Theme.accent)
                    ink: cell.routed && cell.index === 0 ? Theme.textOnStrong : Theme.text
                    Accessible.name: cell.index === 0 ? qsTr("Enviar %1 para o Master").arg(row.name)
                                                      : qsTr("Enviar %1 para o bus %2").arg(row.name).arg(cell.modelData)
                    // A célula desligada não tem texto: o estado vai para o leitor de tela.
                    Accessible.checkable: true
                    Accessible.checked: cell.routed
                    onClicked: App.audioRouting.toggle(row.index, cell.modelData)
                }
            }
        }
    }
}

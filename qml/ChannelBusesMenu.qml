pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

// Envio de um canal do mixer: um botão de 36 px por mixagem (Master e buses ativos), aceso
// quando o canal vai para ela. Fica aberto para ligar vários; Esc ou clique fora fecha.
Popup {
    id: menu

    required property int row
    required property string channelName
    required property int mixes
    required property var choices // [{letter, mix}]: M e os buses ativos

    padding: 10
    margins: 8 // nunca sai da janela
    closePolicy: Popup.CloseOnEscape | Popup.CloseOnPressOutside

    ModalTracker { watched: menu }

    background: Rectangle {
        radius: Theme.radiusControl
        color: Theme.panel
        border.color: Theme.panelBorder
    }

    contentItem: ColumnLayout {
        spacing: 8

        Text {
            text: qsTr("Envio de %1").arg(menu.channelName)
            color: Theme.textSecondary
            font.family: Theme.sans
            font.pixelSize: 11
            font.weight: Font.DemiBold
        }

        Row {
            spacing: 6

            Repeater {
                model: menu.choices

                TButton {
                    required property var modelData
                    readonly property bool routed: (menu.mixes & (1 << modelData.mix)) !== 0
                    readonly property bool isMasterMix: modelData.mix === 0

                    width: 40
                    implicitHeight: 36
                    leftPadding: 0
                    rightPadding: 0
                    textSize: 12
                    text: modelData.letter
                    fill: !routed ? Theme.button : (isMasterMix ? Theme.previewLabel : Theme.selected)
                    stroke: !routed ? Theme.fieldBorder : (isMasterMix ? Theme.preview : Theme.accent)
                    ink: !routed ? Theme.textTertiary : (isMasterMix ? Theme.textOnStrong : Theme.text)
                    Accessible.name: isMasterMix ? qsTr("Enviar %1 para o Master").arg(menu.channelName)
                                                 : qsTr("Enviar %1 para o bus %2").arg(menu.channelName).arg(modelData.letter)
                    Accessible.checkable: true
                    Accessible.checked: routed
                    onClicked: App.audioRouting.toggle(menu.row, modelData.letter)
                }
            }
        }

        Text {
            visible: menu.choices.length === 1
            text: qsTr("Ligue buses em Configurações › Áudio.")
            color: Theme.textTertiary
            font.family: Theme.sans
            font.pixelSize: 11
        }
    }
}

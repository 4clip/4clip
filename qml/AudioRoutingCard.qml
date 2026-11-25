pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Layouts

import FourclipUi

// Configurações › Áudio › Roteamento: para cada canal do mixer, o Master e os buses A–E. No
// mockup as linhas são inputs; no 4clip quem vai aos buses são os canais do mixer (mesa,
// microfones). O som dos inputs vai só ao Master.
SettingsCard {
    id: card

    required property AudioSettingsController audio
    readonly property var columns: ["M"].concat(audio.buses.map(bus => bus.letter))

    title: qsTr("Roteamento")
    description: qsTr("Clique numa célula para enviar o canal do mixer àquele bus. Colunas apagadas são buses desativados.")

    RowLayout {
        Layout.fillWidth: true
        spacing: 12

        Text {
            Layout.fillWidth: true
            text: qsTr("O som dos inputs (câmeras, vídeos, listas) vai só para o Master. Também dá para mudar isso no mixer da tela principal, nos botões de bus de cada canal.")
            color: Theme.textSecondary
            font.family: Theme.sans
            font.pixelSize: 12
            wrapMode: Text.WordWrap
        }
        TButton {
            implicitHeight: 32
            textSize: 12
            text: qsTr("Só Master para todos")
            onClicked: App.audioRouting.masterOnlyForAll()
        }
    }

    Rectangle {
        Layout.fillWidth: true
        implicitHeight: grid.implicitHeight
        radius: Theme.radiusControl
        color: "transparent"
        border.color: Theme.cardBorder
        clip: true

        ColumnLayout {
            id: grid
            width: parent.width
            spacing: 0

            AudioRoutingHeader {
                Layout.fillWidth: true
                audio: card.audio
                columns: card.columns
            }

            Repeater {
                model: App.audio

                AudioRoutingRow {
                    Layout.fillWidth: true
                    audio: card.audio
                    columns: card.columns
                }
            }
        }
    }
}

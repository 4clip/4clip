pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Layouts

import FourclipUi

// Configurações › Áudio › Buses auxiliares. O mockup mostra A–G; a libobs mistura até 6 saídas
// (MAX_AUDIO_MIXES): o Master e 5 buses, então a tabela tem A–E e diz isso na tela.
SettingsCard {
    id: card

    required property AudioSettingsController audio

    title: qsTr("Buses auxiliares (A–E)")
    description: qsTr("Mixagens separadas do Master, tocadas numa saída física ou nos fones: por exemplo, só a mesa para o retorno do palco.")

    Text {
        Layout.fillWidth: true
        text: qsTr("O 4clip mistura até 6 saídas: o Master e 5 buses. A transmissão e a gravação usam o Master, a menos que você escolha outro bus nelas; um bus toca na saída física escolhida ou nos fones.")
        color: Theme.textSecondary
        font.family: Theme.sans
        font.pixelSize: 12
        wrapMode: Text.WordWrap
    }

    Rectangle {
        Layout.fillWidth: true
        implicitHeight: table.implicitHeight
        radius: Theme.radiusControl
        color: "transparent"
        border.color: Theme.cardBorder
        clip: true

        ColumnLayout {
            id: table
            width: parent.width
            spacing: 0

            Rectangle {
                Layout.fillWidth: true
                Layout.preferredHeight: 34
                color: Theme.panel
                radius: Theme.radiusControl

                RowLayout {
                    anchors.fill: parent
                    anchors.leftMargin: 12
                    anchors.rightMargin: 12
                    spacing: 12
                    Repeater {
                        // Mesmas larguras do AudioBusRow (mockup: 48px 1fr 1.3fr 140px 64px).
                        model: [
                            { name: qsTr("Bus"), width: 48, share: 0 },
                            { name: qsTr("Nome"), width: 0, share: 10 },
                            { name: qsTr("Saída física"), width: 0, share: 13 },
                            { name: qsTr("Uso"), width: 140, share: 0 },
                            { name: qsTr("Ativo"), width: 64, share: 0 }
                        ]
                        Text {
                            required property var modelData
                            Layout.preferredWidth: modelData.share > 0 ? 1 : modelData.width
                            Layout.fillWidth: modelData.share > 0
                            Layout.horizontalStretchFactor: modelData.share > 0 ? modelData.share : -1
                            text: modelData.name.toUpperCase()
                            color: Theme.textSecondary
                            font.family: Theme.sans
                            font.pixelSize: 11
                            font.weight: Font.Bold
                            font.letterSpacing: 1.0
                        }
                    }
                }
            }

            Repeater {
                model: card.audio.buses

                AudioBusRow {
                    required property int index
                    Layout.fillWidth: true
                    audio: card.audio
                    usage: App.audioRouting.busUsage[index]
                    outputUse: App.busOutputUse.busUse[index]
                }
            }
        }
    }
}

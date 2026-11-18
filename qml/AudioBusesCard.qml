pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Layouts

// Configurações › Áudio › Buses auxiliares e roteamento. Etapa 4: buses e roteamento por
// input precisam das mixagens extras na libobs; por ora a tabela aparece desligada.
ColumnLayout {
    id: buses

    readonly property var busIds: ["A", "B", "C", "D", "E", "F", "G"]

    spacing: 16
    enabled: false

    SettingsCard {
        Layout.fillWidth: true
        title: qsTr("Buses auxiliares (A–G)")
        description: qsTr("Mixagens separadas do Master: por exemplo, só a mesa para a transmissão ou o retorno do palco sem a vinheta.")
        opacity: 0.45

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
                    model: buses.busIds

                    AudioBusRow {
                        Layout.fillWidth: true
                    }
                }
            }
        }
    }

    SettingsCard {
        Layout.fillWidth: true
        title: qsTr("Roteamento")
        description: qsTr("Clique numa célula para enviar o input àquele bus. Colunas apagadas são buses desativados.")
        opacity: 0.45

        RowLayout {
            Layout.fillWidth: true
            Text {
                Layout.fillWidth: true
                text: qsTr("Hoje todos os inputs vão só para o Master.")
                color: Theme.textSecondary
                font.family: Theme.sans
                font.pixelSize: 12
                wrapMode: Text.WordWrap
            }
            TButton {
                implicitHeight: 32
                textSize: 12
                text: qsTr("Só Master para todos")
            }
        }
    }
}

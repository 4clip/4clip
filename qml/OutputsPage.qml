pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Layouts

// Configurações › Saídas externas e multiview (design/mockup/Outputs): o program no telão, o
// multiview para a técnica, NDI e câmera virtual. As mudanças valem na hora.
ColumnLayout {
    id: page

    readonly property OutputLabels labels: OutputLabels {}
    readonly property var outputs: App.externalOutputs

    spacing: 16

    RowLayout {
        Layout.fillWidth: true
        spacing: 12

        ColumnLayout {
            Layout.fillWidth: true
            spacing: 4
            Text {
                text: qsTr("Saídas externas e multiview")
                color: Theme.text
                font.family: Theme.sans
                font.pixelSize: 18
                font.weight: Font.DemiBold
            }
            Text {
                Layout.fillWidth: true
                text: qsTr("Mande o program para o telão, o multiview para a técnica ou qualquer input para a rede. As mudanças aparecem na hora.")
                color: Theme.textSecondary
                font.family: Theme.sans
                font.pixelSize: 12
                wrapMode: Text.WordWrap
            }
        }
        TButton {
            Layout.alignment: Qt.AlignTop
            text: qsTr("Restaurar padrões")
            onClicked: {
                page.outputs.restoreDefaults()
                App.multiview.restoreDefaults()
            }
        }
    }

    PresetPartNotice {
        Layout.fillWidth: true
        part: "outputs"
        text: qsTr("Este preset não guarda o multiview e as saídas: as mudanças desta tela não vão para o arquivo ao salvar.")
    }

    Rectangle {
        Layout.fillWidth: true
        implicitHeight: outputsSection.implicitHeight + 32
        radius: Theme.radiusCard
        color: Theme.card
        border.color: Theme.cardBorder

        ColumnLayout {
            id: outputsSection
            anchors.fill: parent
            anchors.margins: 16
            spacing: 12

            Text {
                text: qsTr("SAÍDAS")
                color: Theme.textSecondary
                font.family: Theme.sans
                font.pixelSize: 11
                font.weight: Font.Bold
                font.letterSpacing: 1.2
            }

            OutputTable {
                Layout.fillWidth: true
                sourceChoices: page.labels.sources(page.outputs.sources)
                destinationChoices: page.labels.destinations(page.outputs.destinations)
            }

            NdiInstallHint {
                Layout.fillWidth: true
                visible: page.labels.needsNdi(page.outputs.destinations)
            }

            Text {
                Layout.fillWidth: true
                text: qsTr("Tela cheia ocupa o monitor inteiro (o cursor some). Para sair dela sem mouse, desative aqui, use o botão Tela cheia do rodapé ou aperte Esc na saída.")
                color: Theme.textSecondary
                font.family: Theme.sans
                font.pixelSize: 12
                wrapMode: Text.WordWrap
            }
        }
    }

    MultiviewEditor {
        Layout.fillWidth: true
    }
}

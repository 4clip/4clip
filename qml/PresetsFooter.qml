pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Layouts

// Rodapé da tela de presets: arquivos faltando do preset escolhido, "abrir ao iniciar"
// e o botão de abrir.
Rectangle {
    id: footer

    property var preset: null
    readonly property var missing: preset ? App.presets.missingFiles(preset.path) : []
    signal openRequested

    implicitHeight: content.implicitHeight + 32
    color: Theme.panel

    Rectangle { width: parent.width; height: 1; color: Theme.panelBorder }

    ColumnLayout {
        id: content
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.verticalCenter: parent.verticalCenter
        anchors.leftMargin: 24
        anchors.rightMargin: 24
        spacing: 12

        // Etapa futura: "Localizar…" para apontar o arquivo novo de cada input.
        Repeater {
            model: footer.missing.slice(0, 3)
            Text {
                required property var modelData
                Layout.fillWidth: true
                text: qsTr("Arquivo faltando em “%1”: %2").arg(modelData.inputName).arg(modelData.file)
                color: Theme.warning
                font.family: Theme.sans
                font.pixelSize: 12
                elide: Text.ElideMiddle
            }
        }

        RowLayout {
            Layout.fillWidth: true
            spacing: 16

            Column {
                Layout.fillWidth: true
                spacing: 2
                Text {
                    width: parent.width
                    text: footer.preset ? footer.preset.name : qsTr("Nenhum preset escolhido")
                    color: Theme.text
                    font.family: Theme.sans
                    font.pixelSize: 14
                    font.weight: Font.DemiBold
                    elide: Text.ElideRight
                }
                Text {
                    width: parent.width
                    visible: !!footer.preset && footer.preset.description.length > 0
                    text: footer.preset ? footer.preset.description : ""
                    color: Theme.textSecondary
                    font.family: Theme.sans
                    font.pixelSize: 12
                    elide: Text.ElideRight
                }
            }

            TSwitchRow {
                Layout.preferredWidth: 340
                visible: !!footer.preset
                title: qsTr("Abrir este preset ao iniciar")
                info: qsTr("Útil no computador fixo da igreja: o Take já abre pronto para o culto.")
                checked: !!footer.preset && footer.preset.autoOpen
                onToggled: on => App.presets.setAutoOpen(footer.preset.path, on)
            }

            TButton {
                implicitHeight: 40
                text: qsTr("Abrir preset")
                enabled: !!footer.preset
                fill: Theme.primary
                stroke: Theme.primary
                ink: "#FFFFFF"
                onClicked: footer.openRequested()
            }
        }
    }
}

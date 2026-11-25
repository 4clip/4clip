pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Dialogs
import QtQuick.Layouts

// Rodapé da tela de presets: arquivos faltando do preset escolhido (cada um com "Localizar…"),
// "abrir ao iniciar" e o botão de abrir.
Rectangle {
    id: footer

    property var preset: null
    readonly property var missing: preset ? App.presets.missingFiles(preset.path) : []
    readonly property int shownMissing: 3
    // Último "Localizar…" e de qual preset ele é (a seleção pode mudar depois).
    property var result: ({})
    property string resultPath: ""
    property string locatingFile: ""
    signal openRequested

    implicitHeight: content.implicitHeight + 32
    color: Theme.panel

    function apply(missingFile, chosenUrl) {
        resultPath = preset.path
        result = App.missingMedia.locateInPreset(preset.path, missingFile, chosenUrl)
    }

    function locate(file) {
        locatingFile = file
        picker.currentFolder = App.missingMedia.startFolder(preset.path)
        picker.open()
    }

    Rectangle { width: parent.width; height: 1; color: Theme.panelBorder }

    FileDialog {
        id: picker
        title: qsTr("Localizar arquivo")
        onAccepted: footer.apply(footer.locatingFile, selectedFile)
    }

    ColumnLayout {
        id: content
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.verticalCenter: parent.verticalCenter
        anchors.leftMargin: 24
        anchors.rightMargin: 24
        spacing: 12

        Repeater {
            model: footer.missing.slice(0, footer.shownMissing)
            MissingFileNotice {
                required property var modelData
                Layout.fillWidth: true
                title: qsTr("Input faltando: %1 · %2").arg(modelData.number).arg(modelData.inputName)
                fileName: modelData.fileName
                folder: modelData.folder
                onLocateRequested: footer.locate(modelData.file)
            }
        }
        Text {
            visible: footer.missing.length > footer.shownMissing
            text: qsTr("e mais %1").arg(footer.missing.length - footer.shownMissing)
            color: Theme.warningText
            font.family: Theme.sans
            font.pixelSize: 12
        }

        LocateResultNote {
            Layout.fillWidth: true
            result: !!footer.preset && footer.resultPath === footer.preset.path ? footer.result : ({})
            savedText: qsTr("O preset já foi atualizado com o caminho novo.")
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
                info: qsTr("Útil no computador fixo da igreja: o 4clip já abre pronto para o evento.")
                checked: !!footer.preset && footer.preset.autoOpen
                onToggled: on => App.presets.setAutoOpen(footer.preset.path, on)
            }

            TButton {
                implicitHeight: 40
                text: footer.missing.length > 0 ? qsTr("Abrir mesmo assim") : qsTr("Abrir preset")
                enabled: !!footer.preset
                fill: Theme.primary
                stroke: Theme.primary
                ink: Theme.textOnPrimary
                onClicked: footer.openRequested()
            }
        }
    }
}

import QtQuick
import QtQuick.Dialogs
import QtQuick.Layouts

// Arquivo de uma transição (vídeo ou trilha do Stinger): caminho, "Escolher…" e "Tirar".
// `picked` recebe a URL do seletor (o controlador converte para caminho local).
FormField {
    id: field

    property string path
    property string dialogTitle
    property var nameFilters: []
    property string placeholder: qsTr("Nenhum arquivo escolhido")
    signal picked(string url)
    signal cleared

    FileDialog {
        id: picker
        title: field.dialogTitle
        nameFilters: field.nameFilters
        onAccepted: field.picked(selectedFile.toString())
    }

    RowLayout {
        Layout.fillWidth: true
        spacing: 8

        TTextField {
            Layout.fillWidth: true
            readOnly: true
            mono: true
            text: field.path
            placeholderText: field.placeholder
            Accessible.name: field.label
        }
        TButton {
            implicitHeight: 36
            text: qsTr("Escolher…")
            Accessible.name: qsTr("Escolher %1").arg(field.label)
            // A pasta de mídia (Configurações › Geral) ou a do arquivo atual.
            onClicked: {
                picker.currentFolder = App.preferences.startFolderFor(field.path)
                picker.open()
            }
        }
        TButton {
            visible: field.path.length > 0
            implicitWidth: 36
            implicitHeight: 36
            leftPadding: 0
            rightPadding: 0
            text: "×"
            textSize: 16
            Accessible.name: qsTr("Tirar %1").arg(field.label)
            onClicked: field.cleared()
        }
    }
}

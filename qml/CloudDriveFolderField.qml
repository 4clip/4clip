import QtQuick
import QtQuick.Layouts

import FourclipUi

// Pasta do Google Drive que recebe as gravações. Com o acesso "drive.file", o 4clip só enxerga as
// pastas que ele mesmo criou; por isso dá para criar a pasta aqui (ela vira o destino na hora).
FormField {
    id: field

    required property CloudSettingsController cloud
    readonly property GoogleAccountController google: cloud.google
    readonly property var chosen: cloud.settings.drive || ({})

    label: qsTr("Pasta no Google Drive")
    info: qsTr("O 4clip só vê as pastas que ele mesmo criou no seu Drive. Crie uma pasta aqui, por exemplo Gravações da igreja.")
    status: field.google.loadingFolders ? qsTr("Buscando as pastas…")
          : (field.chosen.folderId || "").length === 0 ? qsTr("Nenhuma pasta escolhida.") : ""
    statusIsWarning: !field.google.loadingFolders && (field.chosen.folderId || "").length === 0

    // A pasta escolhida aparece mesmo antes de a lista chegar do Drive.
    function folderChoices() {
        const list = field.google.folders.slice()
        const id = field.chosen.folderId || ""
        if (id.length > 0 && !list.some(folder => folder.id === id))
            list.unshift({ id: id, name: field.chosen.folderName || id })
        return list
    }

    // O nome digitado só some quando a pasta foi criada (se falhar, dá para tentar de novo).
    Connections {
        target: field.google
        function onFolderCreated() { newFolder.text = "" }
    }

    onVisibleChanged: if (visible) field.google.refreshFolders()
    Component.onCompleted: if (visible) field.google.refreshFolders()

    RowLayout {
        Layout.fillWidth: true
        spacing: 8

        TComboBox {
            id: folders
            Layout.fillWidth: true
            model: field.folderChoices()
            currentIndex: count > 0 ? indexOfValue(field.chosen.folderId || "") : -1
            displayText: currentIndex >= 0 ? currentText : qsTr("Escolha a pasta")
            Accessible.name: qsTr("Pasta no Google Drive")
            onActivated: index => field.cloud.chooseDriveFolder(valueAt(index), textAt(index))
        }
        TButton {
            implicitHeight: 36
            text: qsTr("Atualizar")
            enabled: !field.google.loadingFolders
            onClicked: field.google.refreshFolders()
        }
    }

    RowLayout {
        Layout.fillWidth: true
        spacing: 8

        TTextField {
            id: newFolder
            Layout.fillWidth: true
            placeholderText: qsTr("Nome da pasta nova")
            Accessible.name: qsTr("Nome da pasta nova")
            onAccepted: create.clicked()
        }
        TButton {
            id: create
            implicitHeight: 36
            text: qsTr("Criar pasta")
            enabled: newFolder.text.trim().length > 0
            onClicked: field.google.createFolder(newFolder.text.trim())
        }
    }
}

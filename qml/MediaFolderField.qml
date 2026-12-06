import QtQuick
import QtQuick.Dialogs
import QtQuick.Layouts

// Pasta padrão de mídia (Configurações › Geral): de onde os seletores de vídeo, imagem, lista e
// slides abrem. Escolher, abrir no Finder e o espaço livre do disco (App.preferences).
FormField {
    id: field

    readonly property var prefs: App.preferences

    label: qsTr("Pasta padrão de mídia")
    info: qsTr("Vídeos, imagens, listas e slides abrem a partir desta pasta quando o campo do arquivo está vazio.")
    statusIsWarning: prefs.mediaFolderMissing
    status: prefs.mediaFolderUnreadable
            ? qsTr("Sem permissão para abrir a pasta escolhida. Os seletores abrem em %1.").arg(prefs.mediaFolderLabel)
            : prefs.mediaFolderMissing
            ? qsTr("A pasta escolhida não existe mais. Os seletores abrem em %1.").arg(prefs.mediaFolderLabel)
            : prefs.freeSpaceGb >= 0
              ? qsTr("Espaço livre: %1 GB").arg(Number(prefs.freeSpaceGb).toLocaleString(Qt.locale(), "f", 0))
              : ""

    FolderDialog {
        id: picker
        title: qsTr("Pasta padrão de mídia")
        currentFolder: field.prefs.mediaFolderUrl
        onAccepted: field.prefs.chooseMediaFolder(selectedFolder)
    }

    RowLayout {
        Layout.fillWidth: true
        spacing: 8

        TTextField {
            Layout.fillWidth: true
            readOnly: true
            mono: true
            text: field.prefs.mediaFolderLabel
            Accessible.name: qsTr("Pasta padrão de mídia")
        }
        TButton {
            implicitHeight: 36
            text: qsTr("Escolher pasta…")
            onClicked: picker.open()
        }
        TButton {
            implicitHeight: 36
            // O gerenciador de arquivos de cada sistema.
            text: Qt.platform.os === "osx" ? qsTr("Abrir no Finder")
                : Qt.platform.os === "windows" ? qsTr("Abrir no Explorador de Arquivos")
                : qsTr("Abrir a pasta")
            onClicked: Qt.openUrlExternally(field.prefs.mediaFolderUrl)
        }
    }
}

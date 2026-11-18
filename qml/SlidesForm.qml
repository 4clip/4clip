import QtQuick
import QtQuick.Dialogs
import QtQuick.Layouts

// Formulário de Slides: um PDF; cada página vira um slide que o operador avança.
FormSection {
    id: root

    property InputDraftState form
    readonly property string file: form.setting("file", "")
    readonly property int pages: file.length > 0 ? App.inputLibrary.pdfPageCount(file) : 0

    title: qsTr("Apresentação")

    FileDialog {
        id: picker
        title: qsTr("Escolher apresentação em PDF")
        nameFilters: [qsTr("PDF (*.pdf)")]
        onAccepted: {
            const path = root.form.localPath(selectedFile)
            root.form.setSetting("file", path)
            root.form.set("sourceLabel", root.form.fileName(path))
        }
    }

    FormField {
        Layout.fillWidth: true
        label: qsTr("Arquivo PDF")
        info: qsTr("No PowerPoint, Keynote ou Google Slides: Arquivo › Exportar › PDF. Animações viram páginas paradas. Durante o evento, avance com ‹ › no cartão.")
        statusIsWarning: root.file.length > 0 && root.pages === 0
        status: root.file.length === 0 ? ""
              : root.pages > 0 ? qsTr("%n página(s)", "", root.pages)
                               : qsTr("Este PDF não abriu. Exporte de novo e tente outra vez.")

        RowLayout {
            Layout.fillWidth: true
            spacing: 8

            TTextField {
                Layout.fillWidth: true
                readOnly: true
                mono: true
                text: root.file
                placeholderText: qsTr("Nenhum arquivo escolhido")
            }
            TButton {
                implicitHeight: 36
                text: qsTr("Escolher…")
                // Conferida a cada abertura: campo vazio, a pasta de mídia (Configurações › Geral), que
                // pode ter saído ou voltado (disco externo); senão, a pasta do arquivo atual.
                onClicked: {
                    picker.currentFolder = App.preferences.startFolderFor(root.file)
                    picker.open()
                }
            }
        }
    }
}

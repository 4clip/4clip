pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Dialogs
import QtQuick.Layouts

// Formulário de inputs de arquivo: imagem ou vídeo/áudio.
FormSection {
    id: root

    property InputDraftState form
    property int kind: InputKind.Image
    readonly property bool isImage: kind === InputKind.Image
    readonly property string file: form.setting("file", "")

    title: qsTr("Arquivo")

    FileDialog {
        id: picker
        title: root.isImage ? qsTr("Escolher imagem") : qsTr("Escolher vídeo ou áudio")
        nameFilters: root.isImage
                     ? [qsTr("Imagens (*.png *.jpg *.jpeg *.gif *.bmp *.webp)")]
                     : [qsTr("Vídeo e áudio (*.mp4 *.mov *.mkv *.avi *.mp3 *.wav *.aac *.m4a)")]
        onAccepted: {
            const path = root.form.localPath(selectedFile)
            root.form.setSetting("file", path)
            root.form.set("sourceLabel", root.form.fileName(path))
        }
    }

    FormField {
        Layout.fillWidth: true
        label: root.isImage ? qsTr("Imagem") : qsTr("Vídeo ou áudio")
        info: root.isImage ? qsTr("PNG com fundo transparente funciona como logo por cima das câmeras.")
                           : qsTr("O arquivo continua na pasta original. Se ele for movido, o input fica sem mídia.")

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

    FormField {
        visible: root.isImage
        Layout.fillWidth: true
        label: qsTr("Ajuste na tela")

        RowLayout {
            Layout.fillWidth: true
            spacing: 8

            Repeater {
                model: [
                    { id: "contain", name: qsTr("Ajustar"), hint: qsTr("Mostra tudo, com bordas") },
                    { id: "fill", name: qsTr("Esticar"), hint: qsTr("Ocupa tudo, pode deformar") },
                    { id: "corner", name: qsTr("Canto"), hint: qsTr("Tamanho real, no canto") }
                ]

                delegate: TButton {
                    required property var modelData
                    readonly property bool current: root.form.setting("fit", "contain") === modelData.id

                    Layout.fillWidth: true
                    text: modelData.name
                    subtitle: modelData.hint
                    fill: current ? Theme.selected : Theme.button
                    stroke: current ? Theme.accent : Theme.fieldBorder
                    onClicked: root.form.setSetting("fit", modelData.id)
                }
            }
        }
    }

    TSwitchRow {
        visible: !root.isImage
        Layout.fillWidth: true
        title: qsTr("Repetir")
        info: qsTr("Volta ao começo quando terminar (vinhetas de fundo, músicas de espera).")
        checked: root.form.setting("loop", false)
        onToggled: on => root.form.setSetting("loop", on)
    }
}

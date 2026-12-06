import QtQuick
import QtQuick.Dialogs
import QtQuick.Layouts

// Formulário de Slides: um PDF ou uma apresentação (PowerPoint, Keynote, Impress), convertida
// neste computador (App.slideConversion); cada página vira um slide que o operador avança.
FormSection {
    id: root

    property InputDraftState form
    readonly property SlideConversionController conversion: App.slideConversion
    readonly property string file: form.setting("file", "")
    // `conversion.pages` é do arquivo acompanhado (watch), que é sempre este.
    readonly property int pages: file.length > 0 ? conversion.pages : 0
    readonly property bool busy: conversion.converting || conversion.error.length > 0

    title: qsTr("Apresentação")

    onFileChanged: conversion.watch(file)
    Component.onCompleted: conversion.watch(file)
    Component.onDestruction: conversion.watch("")

    FileDialog {
        id: picker
        title: qsTr("Escolher apresentação")
        nameFilters: [qsTr("PDF ou apresentação (%1)").arg(root.conversion.filePatterns)]
        onAccepted: {
            const path = root.form.localPath(selectedFile)
            root.form.setSetting("file", path)
            root.form.set("sourceLabel", root.form.fileName(path))
        }
    }

    FormField {
        Layout.fillWidth: true
        label: qsTr("Arquivo")
        info: qsTr("PDF, PowerPoint (.pptx, .ppt), Keynote (.key) ou Impress (.odp). A apresentação é convertida neste computador, pelo Keynote, PowerPoint ou LibreOffice, só na primeira vez: depois o mesmo arquivo abre na hora. Animações e transições do arquivo não passam: cada slide vira uma imagem parada. Durante o evento, avance com ‹ › no cartão.")
        statusIsWarning: root.file.length > 0 && root.pages === 0
        status: root.file.length === 0 || root.busy ? ""
              : root.pages > 0 ? qsTr("%n página(s)", "", root.pages)
                               : qsTr("Este arquivo não abriu. Exporte em PDF e tente outra vez.")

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

        SlideConversionStatus {
            Layout.fillWidth: true
        }
    }
}

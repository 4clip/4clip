pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Dialogs
import QtQuick.Layouts

// Arquivos do input aberto no painel de propriedades que não existem mais, cada um com
// "Localizar…". A troca vale na hora no projeto aberto (App.missingMedia.locateInProject).
ColumnLayout {
    id: root

    property int inputId: -1
    // O painel está aberto: ao reabrir (mesmo input), a lista é relida e a nota antiga some.
    property bool active: true
    property var missing: []
    property var result: ({})
    property string locatingFile: ""
    // O caminho mudou: o painel relê o rascunho para não desfazer a troca.
    signal relocated

    visible: missing.length > 0 || note.visible
    spacing: 8

    function refresh() { missing = App.missingMedia.missingOf(inputId) }
    function restart() { result = {}; refresh() }
    onInputIdChanged: restart()
    onActiveChanged: if (active) restart()
    Component.onCompleted: refresh()

    // O input mudou por outro caminho ("Escolher…" do formulário, Localizar… na tela de
    // presets): relê. Só a troca do input inteiro (sem papéis) interessa, não o andamento.
    Connections {
        target: App.inputs
        function onDataChanged(topLeft, bottomRight, roles) {
            if (roles.length === 0)
                root.refresh()
        }
    }

    FileDialog {
        id: picker
        title: qsTr("Localizar arquivo")
        onAccepted: {
            root.result = App.missingMedia.locateInProject(root.locatingFile, selectedFile)
            root.refresh()
            if (note.ok)
                root.relocated()
        }
    }

    Repeater {
        model: root.missing
        MissingFileNotice {
            required property var modelData
            Layout.fillWidth: true
            title: qsTr("Arquivo faltando")
            fileName: modelData.fileName
            folder: modelData.folder
            onLocateRequested: {
                root.locatingFile = modelData.file
                picker.currentFolder = App.missingMedia.startFolder(App.presets.currentPath)
                picker.open()
            }
        }
    }

    LocateResultNote {
        id: note
        Layout.fillWidth: true
        result: root.result
        savedText: qsTr("O input já usa o arquivo novo; salve o preset para guardar.")
    }
}

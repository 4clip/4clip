pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Dialogs
import QtQuick.Layouts

// Formulário de Lista/Playlist: vídeos, áudios e imagens tocados em sequência.
FormSection {
    id: root

    property InputDraftState form
    readonly property var items: form.setting("items", [])

    title: qsTr("Itens da lista")
    info: qsTr("Vídeo e áudio avançam sozinhos quando terminam; imagens ficam na tela o tempo escolhido em cada linha.")

    function setItems(list) {
        form.setSetting("items", list)
        form.set("sourceLabel", qsTr("%n item(ns)", "", list.length))
    }

    function addFiles(urls) {
        const list = items.slice()
        for (const url of urls)
            list.push({ file: form.localPath(url), seconds: 8 })
        setItems(list)
    }

    function move(index, delta) {
        const target = index + delta
        if (target < 0 || target >= items.length)
            return
        const list = items.slice()
        const moved = list.splice(index, 1)[0]
        list.splice(target, 0, moved)
        setItems(list)
    }

    function removeAt(index) {
        const list = items.slice()
        list.splice(index, 1)
        setItems(list)
    }

    function setSeconds(index, seconds) {
        const list = items.slice()
        list[index] = Object.assign({}, list[index], { seconds: seconds })
        setItems(list)
    }

    FileDialog {
        id: picker
        title: qsTr("Adicionar arquivos à lista")
        fileMode: FileDialog.OpenFiles
        nameFilters: [qsTr("Vídeo, áudio e imagem (*.mp4 *.mov *.mkv *.m4v *.webm *.mp3 *.wav *.m4a *.aac *.png *.jpg *.jpeg *.gif *.webp)")]
        onAccepted: root.addFiles(selectedFiles)
    }

    ColumnLayout {
        Layout.fillWidth: true
        spacing: 6

        Repeater {
            model: root.items

            delegate: PlaylistRow {
                required property var modelData
                required property int index

                Layout.fillWidth: true
                position: index
                file: modelData.file
                seconds: modelData.seconds !== undefined ? modelData.seconds : 8
                isFirst: index === 0
                isLast: index === root.items.length - 1
                onMoveRequested: delta => root.move(index, delta)
                onRemoveRequested: root.removeAt(index)
                onSecondsEdited: value => root.setSeconds(index, value)
            }
        }

        TButton {
            Layout.fillWidth: true
            text: qsTr("+  Adicionar arquivos…")
            // Conferida a cada abertura: lista vazia, a pasta de mídia (Configurações › Geral), que
            // pode ter saído ou voltado (disco externo); senão, a pasta do último arquivo.
            onClicked: {
                picker.currentFolder = App.preferences.startFolderFor(root.items.length > 0 ? root.items[root.items.length - 1].file : "")
                picker.open()
            }
        }
    }

    TSwitchRow {
        Layout.fillWidth: true
        title: qsTr("Repetir a lista")
        info: qsTr("Ao chegar no fim, volta para o primeiro item.")
        checked: root.form.setting("loop", false)
        onToggled: on => root.form.setSetting("loop", on)
    }

    TSwitchRow {
        Layout.fillWidth: true
        title: qsTr("Ordem aleatória")
        info: qsTr("Bom para músicas de espera antes do evento.")
        checked: root.form.setting("shuffle", false)
        onToggled: on => root.form.setSetting("shuffle", on)
    }
}

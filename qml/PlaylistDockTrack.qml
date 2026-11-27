pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls.Basic

// Trilho da faixa da Playlist: os itens em cartões, na ordem em que vão ao ar, e o alvo de
// adicionar no fim. Recebe inputs arrastados da grade (chaves "fourclip/input/<id>", as mesmas
// das abas) e reordena os próprios itens arrastando ("fourclip/playlist-row/<posição>").
ListView {
    id: track

    readonly property string inputKeyPrefix: "fourclip/input/"
    readonly property string rowKeyPrefix: "fourclip/playlist-row/"

    function inputIds(keys: list<string>): list<int> {
        return keys.filter(k => k.startsWith(track.inputKeyPrefix))
                   .map(k => Number(k.slice(track.inputKeyPrefix.length)))
    }

    function draggedRow(keys: list<string>): int {
        const key = keys.find(k => k.startsWith(track.rowKeyPrefix))
        return key ? Number(key.slice(track.rowKeyPrefix.length)) : -1
    }

    // Soltar sobre o cartão `at` (App.playlist.count = no fim): inputs da grade entram antes dele;
    // um item da lista vai para o lugar dele (vindo da esquerda, fica logo depois).
    function dropAt(at: int, keys: list<string>) {
        const from = draggedRow(keys)
        if (from >= 0)
            App.playlist.move(from, from < at ? Math.min(at, App.playlist.count - 1) : at)
        else
            App.playlist.insertInputs(inputIds(keys), at)
    }

    orientation: ListView.Horizontal
    spacing: 10
    clip: true
    model: App.playlist.items
    boundsBehavior: Flickable.StopAtBounds
    ScrollBar.horizontal: ScrollBar {}

    delegate: PlaylistDockCard {
        anchors.verticalCenter: parent?.verticalCenter
        onDragRequested: (row, point) => ghost.begin(row, point)
        onDragMoved: point => ghost.follow(point)
        onDragFinished: ghost.end()
        onDropped: (row, keys) => track.dropAt(row, keys)
    }

    footer: Item {
        width: addTarget.width + track.spacing
        height: track.height

        PlaylistAddTarget {
            id: addTarget
            x: track.spacing
            anchors.verticalCenter: parent.verticalCenter
            onDropped: keys => track.dropAt(App.playlist.count, keys)
        }
    }

    // Etiqueta que segue o ponteiro enquanto um item é arrastado (por cima de tudo).
    Rectangle {
        id: ghost

        property int row: -1

        function begin(fromRow: int, point: point) {
            row = fromRow
            follow(point)
        }
        function follow(point: point) {
            x = point.x - width / 2
            y = point.y - height / 2
        }
        function end() {
            if (Drag.active)
                Drag.drop()
            row = -1
        }

        parent: Overlay.overlay
        visible: row >= 0
        width: label.implicitWidth + 20
        height: 28
        radius: Theme.radiusControl
        color: Theme.selected
        border.color: Theme.accent
        Drag.active: visible
        Drag.keys: ["fourclip/playlist-row", track.rowKeyPrefix + row]
        Drag.hotSpot.x: width / 2
        Drag.hotSpot.y: height / 2

        Text {
            id: label
            anchors.centerIn: parent
            text: qsTr("Item %1").arg(ghost.row + 1)
            color: Theme.text
            font.family: Theme.sans
            font.pixelSize: 12
            font.weight: Font.DemiBold
        }
    }
}

import QtQuick
import QtQuick.Layouts

// Faixa da Playlist compacta (janela baixa ou escolha do operador): uma linha com os controles,
// o que está no ar e o que vem depois.
RowLayout {
    id: row

    // A janela tem altura para a faixa aberta; sem ela, "Ver a lista" não aparece.
    property bool canOpen: true

    spacing: 8

    PlaylistMainButton {
        implicitHeight: 32
    }
    TButton {
        implicitWidth: 36
        implicitHeight: 32
        leftPadding: 0
        rightPadding: 0
        text: App.playlist.paused ? "▶" : "⏸"
        enabled: App.playlist.running
        Accessible.name: App.playlist.paused ? qsTr("Retomar a Playlist") : qsTr("Pausar a Playlist")
        onClicked: App.playlist.paused ? App.playlist.resume() : App.playlist.pause()
    }
    TButton {
        implicitWidth: 36
        implicitHeight: 32
        leftPadding: 0
        rightPadding: 0
        text: "⏭"
        enabled: App.playlist.running
        Accessible.name: qsTr("Pular para o próximo item da Playlist")
        onClicked: App.playlist.next()
    }
    Rectangle {
        implicitWidth: 1
        implicitHeight: 22
        color: Theme.fieldBorder
    }
    Text {
        Layout.fillWidth: true
        visible: App.playlist.running && App.playlist.currentName.length > 0 && !App.playlist.paused
        text: App.playlist.nextName.length > 0
              ? qsTr("No ar: %1 · %2  →  depois: %3").arg(App.playlist.currentName).arg(App.playlist.remainingText).arg(App.playlist.nextName)
              : qsTr("No ar: %1 · %2").arg(App.playlist.currentName).arg(App.playlist.remainingText)
        color: Theme.text
        font.family: Theme.sans
        font.pixelSize: 12
        elide: Text.ElideRight
    }
    PlaylistStatus {
        Layout.fillWidth: true
        visible: !App.playlist.running || App.playlist.currentName.length === 0 || App.playlist.paused
    }
    TButton {
        visible: row.canOpen
        implicitHeight: 32
        text: qsTr("▴ Ver a lista")
        Accessible.name: qsTr("Abrir a faixa da Playlist com a lista")
        onClicked: App.workspace.playlistDock = "open"
    }
}

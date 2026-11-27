import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

// Coluna de comando da faixa da Playlist aberta: Iniciar/Parar/Retomar, Pausar, Próximo,
// transição, Repetir, estado e o botão de compactar.
ColumnLayout {
    id: controls

    // Quick Play, corte seco e os botões de transição do painel, pelo nome.
    readonly property var transitionChoices: [
        { id: "", name: qsTr("Quick Play (a do input)") },
        { id: "Cut", name: qsTr("Corte seco") }
    ].concat(App.switcher.transitions.map(button => ({ id: button.name, name: button.name })))

    spacing: 8

    RowLayout {
        Layout.fillWidth: true
        spacing: 8

        Text {
            text: qsTr("Playlist")
            color: Theme.text
            font.family: Theme.sans
            font.pixelSize: 14
            font.weight: Font.DemiBold
        }
        InfoTip {
            text: qsTr("Inputs que vão ao ar sozinhos, um depois do outro, cada um pelo seu tempo. Se você levar outro input ao ar, a Playlist pausa. Para o roteiro do culto, use a Programação.")
        }
        Item { Layout.fillWidth: true }
        TButton {
            implicitWidth: 36
            implicitHeight: 36
            leftPadding: 0
            rightPadding: 0
            text: "▾"
            fill: "transparent"
            stroke: "transparent"
            ink: Theme.textSecondary
            Accessible.name: qsTr("Compactar a faixa da Playlist")
            onClicked: App.workspace.playlistDock = "compact"
        }
    }

    RowLayout {
        Layout.fillWidth: true
        spacing: 6

        PlaylistMainButton {
            Layout.fillWidth: true
            implicitHeight: 36
        }
        TButton {
            implicitWidth: 40
            implicitHeight: 36
            leftPadding: 0
            rightPadding: 0
            text: App.playlist.paused ? "▶" : "⏸"
            enabled: App.playlist.running
            Accessible.name: App.playlist.paused ? qsTr("Retomar a Playlist") : qsTr("Pausar a Playlist")
            onClicked: App.playlist.paused ? App.playlist.resume() : App.playlist.pause()
        }
        TButton {
            implicitWidth: 40
            implicitHeight: 36
            leftPadding: 0
            rightPadding: 0
            text: "⏭"
            enabled: App.playlist.running
            Accessible.name: qsTr("Pular para o próximo item da Playlist")
            onClicked: App.playlist.next()
        }
    }

    RowLayout {
        Layout.fillWidth: true
        spacing: 8

        TComboBox {
            Layout.fillWidth: true
            implicitHeight: 30
            model: controls.transitionChoices
            textRole: "name"
            valueRole: "id"
            currentIndex: count > 0 ? Math.max(0, indexOfValue(App.playlist.transition)) : -1
            Accessible.name: qsTr("Transição entre os itens da Playlist")
            onActivated: index => App.playlist.transition = valueAt(index)
        }
        Text {
            text: qsTr("Repetir")
            color: Theme.textSecondary
            font.family: Theme.sans
            font.pixelSize: 12
        }
        RundownToggle {
            checked: App.playlist.loop
            ToolTip.text: qsTr("Repetir: depois do último item, volta ao primeiro")
            Accessible.name: qsTr("Repetir a Playlist")
            onToggled: App.playlist.loop = checked
        }
    }

    PlaylistStatus {
        Layout.fillWidth: true
    }
}

import QtQuick
import QtQuick.Layouts

// Faixa da Playlist acima do rodapé (docs/ARCHITECTURE.md, "Playlist do rodapé"). Fica aberta
// enquanto o operador usa a grade, nunca fecha sozinha. Aberta: comando à esquerda e os itens
// em cartões; compacta: uma linha com os controles e o que está no ar. O modo fica no preset
// (App.workspace.playlistDock); sem altura para a faixa aberta, ela compacta sozinha.
Rectangle {
    id: dock

    // A janela tem altura para a faixa aberta sem tirar o mínimo da grade.
    property bool roomForOpen: true
    readonly property string mode: App.workspace.playlistDock
    readonly property bool compact: mode === "compact" || (mode === "open" && !roomForOpen)

    readonly property int openHeight: 180
    readonly property int compactHeight: 48

    visible: mode !== "hidden"
    implicitHeight: !visible ? 0 : compact ? compactHeight : openHeight
    radius: Theme.radiusCard
    color: Theme.panel
    border.color: App.playlist.paused ? Theme.warning : Theme.panelBorder

    // Capturas: --open=playlist abre a faixa; --open=playlist-demo também põe os inputs 4 a 7 na
    // lista e começa a tocar. Espera o preset carregar (ele traz o modo da faixa).
    Timer {
        running: Qt.application.arguments.some(a => a.startsWith("--open=playlist"))
        interval: 800
        onTriggered: {
            App.workspace.playlistDock = "open"
            if (Qt.application.arguments.indexOf("--open=playlist-demo") >= 0 && App.playlist.count === 0) {
                App.playlist.insertInputs([4, 5, 6, 7], -1)
                App.playlist.start()
            }
        }
    }

    PlaylistDockCompact {
        canOpen: dock.roomForOpen
        anchors.fill: parent
        anchors.leftMargin: 10
        anchors.rightMargin: 10
        visible: dock.compact
    }

    RowLayout {
        anchors.fill: parent
        anchors.margins: 10
        visible: !dock.compact
        spacing: 12

        PlaylistDockControls {
            Layout.preferredWidth: 260
            Layout.maximumWidth: 260
            Layout.fillWidth: false
            Layout.alignment: Qt.AlignTop
        }
        Rectangle {
            Layout.fillHeight: true
            implicitWidth: 1
            color: Theme.panelBorder
        }
        PlaylistDockTrack {
            Layout.fillWidth: true
            Layout.fillHeight: true
            Layout.minimumWidth: 200
        }
    }

    // Tirar um item tem Desfazer por alguns segundos.
    Rectangle {
        id: undoBar
        anchors.right: parent.right
        anchors.bottom: parent.top
        anchors.bottomMargin: 6
        visible: App.playlist.canRestore && undoTimer.running
        width: undoRow.implicitWidth + 20
        height: 42
        radius: Theme.radiusControl
        color: Theme.panel
        border.color: Theme.fieldBorder

        RowLayout {
            id: undoRow
            anchors.centerIn: parent
            spacing: 10
            Text {
                text: qsTr("Item tirado da Playlist")
                color: Theme.text
                font.family: Theme.sans
                font.pixelSize: 12
            }
            TButton {
                implicitHeight: 32
                text: qsTr("Desfazer")
                fill: Theme.primary
                stroke: Theme.primary
                ink: Theme.textOnPrimary
                onClicked: App.playlist.restoreRemoved()
            }
        }
    }
    Timer {
        id: undoTimer
        interval: 5000
    }
    Connections {
        target: App.playlist
        function onRemovedChanged() {
            if (App.playlist.canRestore)
                undoTimer.restart()
        }
    }
}

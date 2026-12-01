pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Layouts

// Um item da faixa da Playlist, como um cartão da grade: miniatura, número e nome, tempo e a
// faixa de estado (NO AR com a barra que esvazia, PRÓXIMO, PAUSADA, PRIMEIRO, ÚLTIMO).
// Clique manda o input ao preview; duplo clique toca a Playlist a partir daqui. Arrastar
// reordena (quem desenha a etiqueta do arraste é a faixa); soltar inputs da grade aqui
// insere antes deste item.
Rectangle {
    id: card

    required property int index
    required property int inputId
    required property int number
    required property string name
    required property string duration
    required property int durationMs
    required property bool current
    required property bool autoTime
    required property bool video
    required property string mediaDuration

    // A faixa: começar o arraste deste item e soltar algo sobre ele.
    signal dragRequested(int row, point scenePoint)
    signal dragMoved(point scenePoint)
    signal dragFinished()
    signal dropped(int row, list<string> keys)

    readonly property bool onAir: App.playlist.running && current
    readonly property bool isNext: index === App.playlist.nextIndex
    readonly property bool frozen: onAir && App.playlist.paused
    readonly property bool played: App.playlist.running && App.playlist.currentIndex >= 0
                                   && index < App.playlist.currentIndex
    readonly property bool last: index === App.playlist.count - 1
    readonly property string band: frozen ? qsTr("PAUSADA")
                                 : onAir ? qsTr("NO AR · %1").arg(App.playlist.remainingText)
                                 : isNext ? qsTr("PRÓXIMO")
                                 : !App.playlist.running && index === 0 ? qsTr("PRIMEIRO")
                                 : App.playlist.running && !App.playlist.loop && last ? qsTr("ÚLTIMO") : ""
    readonly property color stateColor: frozen ? Theme.warning : onAir ? Theme.program
                                        : isNext ? Theme.preview : Theme.cardBorder

    implicitWidth: 140
    implicitHeight: 134
    radius: Theme.radiusCard
    color: Theme.card
    border.width: 2
    border.color: dropArea.containsDrag ? Theme.accent : stateColor
    opacity: played ? 0.6 : 1

    Accessible.role: Accessible.ListItem
    Accessible.name: band.length > 0 ? qsTr("%1 %2, %3").arg(number).arg(name).arg(band)
                                     : qsTr("%1 %2").arg(number).arg(name)

    // Onde o que for solto aqui entra: antes deste item.
    DropArea {
        id: dropArea
        anchors.fill: parent
        keys: ["fourclip/inputs", "fourclip/playlist-row"]
        onDropped: drop => card.dropped(card.index, drop.keys)
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 2
        spacing: 0

        Rectangle {
            id: thumb
            Layout.fillWidth: true
            Layout.preferredHeight: width * 9 / 16
            color: Theme.video
            clip: true

            VideoView {
                anchors.fill: parent
                visible: !App.thumbnails.available
                inputId: card.inputId
                compact: true
            }
            ThumbnailView {
                anchors.fill: parent
                host: App.thumbnails
                target: VideoTarget.Input
                inputId: card.inputId
            }
            Rectangle {
                visible: card.band.length > 0
                anchors { left: parent.left; right: parent.right; top: parent.top }
                height: 18
                color: card.frozen ? Theme.warningBg : card.onAir ? Theme.programLabel
                       : card.isNext ? Theme.previewLabel : Theme.button
                Text {
                    anchors.fill: parent
                    anchors.leftMargin: 6
                    verticalAlignment: Text.AlignVCenter
                    text: card.band
                    color: card.frozen ? Theme.warningText : Theme.textOnPrimary
                    font.family: Theme.sans
                    font.pixelSize: 10
                    font.weight: Font.Bold
                }
            }
            // Quanto já passou do item no ar.
            Rectangle {
                visible: card.onAir
                anchors { left: parent.left; bottom: parent.bottom }
                height: 3
                width: parent.width * App.playlist.progress
                color: card.frozen ? Theme.warning : Theme.program
            }

            TapHandler {
                onTapped: App.switcher.selectPreview(card.inputId)
                onDoubleTapped: App.playlist.startAt(card.index)
            }
            DragHandler {
                id: drag
                target: null
                onActiveChanged: active ? card.dragRequested(card.index, centroid.scenePosition) : card.dragFinished()
                onCentroidChanged: if (active) card.dragMoved(centroid.scenePosition)
            }
        }

        Text {
            Layout.fillWidth: true
            Layout.leftMargin: 6
            Layout.rightMargin: 6
            Layout.topMargin: 4
            text: qsTr("%1 · %2").arg(card.number).arg(card.name)
            color: Theme.text
            font.family: Theme.sans
            font.pixelSize: 12
            font.weight: Font.Medium
            elide: Text.ElideRight
        }

        RowLayout {
            Layout.fillWidth: true
            Layout.leftMargin: 4
            spacing: 2

            TButton {
                implicitHeight: 32
                leftPadding: 6
                rightPadding: 6
                textSize: 11
                text: (card.autoTime ? (card.mediaDuration.length > 0 ? qsTr("Auto · %1").arg(card.mediaDuration)
                                                                     : qsTr("Auto"))
                                     : card.duration) + " ▾"
                ink: Theme.accentText
                Accessible.name: qsTr("Tempo de %1: %2. Abrir as opções").arg(card.name)
                                 .arg(card.autoTime ? qsTr("Auto, até o vídeo acabar") : card.duration)
                onClicked: menu.open()
            }
            Item { Layout.fillWidth: true }
            TButton {
                implicitWidth: 36
                implicitHeight: 32
                leftPadding: 0
                rightPadding: 0
                text: "⋯"
                fill: "transparent"
                stroke: "transparent"
                ink: Theme.textSecondary
                Accessible.name: qsTr("Opções de %1 na Playlist").arg(card.name)
                onClicked: menu.open()
            }
        }
    }

    PlaylistItemMenu {
        id: menu
        y: -height - 4
        row: card.index
        video: card.video
        autoTime: card.autoTime
        durationMs: card.durationMs
    }
}

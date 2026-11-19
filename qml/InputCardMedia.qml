import QtQuick

// Rodapé da miniatura com mídia: tempo restante ("-0:40") e uma barra fina de progresso.
Item {
    id: info

    property var status: ({})
    property color barColor: Theme.accent
    readonly property bool timed: (status.durationMs ?? 0) > 0

    visible: timed

    Rectangle {
        anchors.right: parent.right
        anchors.bottom: bar.top
        anchors.margins: 6
        width: remaining.implicitWidth + 10
        height: 18
        radius: 4
        color: Theme.videoOverlay
        Text {
            id: remaining
            anchors.centerIn: parent
            text: info.status.remainingText ?? ""
            color: info.status.playing === true ? Theme.videoLabel : Theme.videoTextSecondary
            font.family: Theme.mono
            font.pixelSize: 10
            font.weight: Font.DemiBold
        }
    }

    Rectangle {
        id: bar
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.bottom: parent.bottom
        height: 3
        color: Theme.videoShade
        Rectangle {
            width: parent.width * Math.max(0, Math.min(1, info.status.progress ?? 0))
            height: parent.height
            color: info.barColor
        }
    }
}

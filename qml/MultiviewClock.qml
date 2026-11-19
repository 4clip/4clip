import QtQuick

// Hora atual e há quanto tempo está no ar (ou gravando), no canto do multiview.
Row {
    id: clock

    property int textSize: 11
    property string now: Qt.formatTime(new Date(), "hh:mm:ss")
    readonly property bool onAir: App.output.streaming || App.output.recording

    spacing: 6

    Timer {
        interval: 1000
        repeat: true
        running: clock.visible
        triggeredOnStart: true
        onTriggered: clock.now = Qt.formatTime(new Date(), "hh:mm:ss")
    }

    component Badge: Rectangle {
        id: badge
        property alias text: label.text
        property int textSize: 11
        width: label.implicitWidth + 14
        height: label.implicitHeight + 6
        radius: 4
        Text {
            id: label
            anchors.centerIn: parent
            color: Theme.videoLabel
            font.family: Theme.mono
            font.pixelSize: badge.textSize
            font.weight: Font.DemiBold
        }
    }

    Badge {
        color: Qt.alpha(Theme.videoBackdrop, 0.9)
        textSize: clock.textSize
        text: clock.now
    }

    Badge {
        visible: clock.onAir
        color: Theme.programLabel
        textSize: clock.textSize
        text: App.output.streaming ? qsTr("AO VIVO %1").arg(App.output.streamingTime)
                                   : qsTr("GRAVANDO %1").arg(App.output.recordingTime)
    }
}

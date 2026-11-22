pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Layouts

// Canal do mixer: nome, volume em dB, medidores L/R, fader, mudo e envio aos buses ativos.
Rectangle {
    id: strip

    required property int index
    required property string name
    required property real volumeDb
    required property real levelLeft
    required property real levelRight
    required property bool muted
    required property int mixes
    required property bool isMaster

    readonly property real minDb: -60
    readonly property real maxDb: 10

    implicitWidth: 64
    radius: 6
    color: Theme.card
    border.color: Theme.cardBorder

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 6
        spacing: 6

        Text {
            Layout.fillWidth: true
            text: strip.name
            color: Theme.text
            font.family: Theme.sans
            font.pixelSize: 11
            font.weight: Font.DemiBold
            horizontalAlignment: Text.AlignHCenter
            elide: Text.ElideRight
        }

        Text {
            Layout.fillWidth: true
            text: strip.volumeDb.toFixed(1).replace(".", ",")
            color: Theme.textSecondary
            font.family: Theme.mono
            font.pixelSize: 11
            horizontalAlignment: Text.AlignHCenter
        }

        RowLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            spacing: 3

            Item { Layout.fillWidth: true }
            AudioMeter { Layout.fillHeight: true; levelDb: strip.levelLeft; dimmed: strip.muted }
            AudioMeter { Layout.fillHeight: true; levelDb: strip.levelRight; dimmed: strip.muted }
            TFader {
                Layout.fillHeight: true
                from: strip.minDb
                to: strip.maxDb
                value: strip.volumeDb
                Accessible.name: qsTr("Volume de %1").arg(strip.name)
                onMoved: App.audio.setVolume(strip.index, value)
            }
            Item { Layout.fillWidth: true }
        }

        TButton {
            Layout.fillWidth: true
            implicitHeight: 26
            leftPadding: 0
            rightPadding: 0
            textSize: 11
            text: qsTr("M")
            fill: strip.muted ? Theme.dangerBg : Theme.button
            stroke: strip.muted ? Theme.program : Theme.fieldBorder
            ink: strip.muted ? Theme.dangerText : Theme.textButton
            Accessible.name: (strip.muted ? qsTr("Tirar mudo de %1") : qsTr("Mutar %1")).arg(strip.name)
            onClicked: App.audio.toggleMute(strip.index)
        }

        ChannelBuses {
            Layout.fillWidth: true
            row: strip.index
            channelName: strip.name
            mixes: strip.mixes
            isMaster: strip.isMaster
        }
    }
}

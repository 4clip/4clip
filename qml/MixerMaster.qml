pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Layouts

// Master fixo à esquerda do mixer, fora da rolagem: "MASTER" em cima e a faixa dele.
ColumnLayout {
    id: master

    spacing: 6

    Text {
        Layout.preferredHeight: 14
        text: qsTr("MASTER")
        color: Theme.textTertiary
        font.family: Theme.sans
        font.pixelSize: 10
        font.weight: Font.Bold
        font.letterSpacing: 1.2
    }
    Item {
        id: holder
        Layout.fillHeight: true
        implicitWidth: 64

        Repeater {
            model: App.audio

            ChannelStrip {
                visible: isMaster
                width: holder.width
                height: holder.height
            }
        }
    }
}

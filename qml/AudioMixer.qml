pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

// Mixer de áudio à direita dos monitores. Rola na horizontal se houver muitos canais.
Rectangle {
    id: root

    radius: Theme.radiusCard
    color: Theme.panel
    border.color: Theme.panelBorder

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 12
        spacing: 10

        RowLayout {
            Layout.fillWidth: true

            Text {
                text: qsTr("ÁUDIO")
                color: Theme.textSecondary
                font.family: Theme.sans
                font.pixelSize: 11
                font.weight: Font.Bold
                font.letterSpacing: 1.2
            }
            Item { Layout.fillWidth: true }
            // M (Master) e os buses ativos, como no mockup ("Buses M · A · B").
            Text {
                text: qsTr("Buses %1").arg(["M"].concat(App.audioSettings.activeBuses.map(bus => bus.letter)).join(" · "))
                color: Theme.textTertiary
                font.family: Theme.sans
                font.pixelSize: 11
            }
        }

        ListView {
            id: channels
            Layout.fillWidth: true
            Layout.fillHeight: true
            orientation: ListView.Horizontal
            spacing: 6
            clip: true
            boundsBehavior: Flickable.StopAtBounds
            model: App.audio

            // Divide a largura entre os canais; abaixo de 64 px, rola.
            readonly property real stripWidth: Math.max(64, (width - spacing * (count - 1)) / Math.max(1, count))

            delegate: ChannelStrip {
                width: channels.stripWidth
                height: channels.height
            }

            ScrollBar.horizontal: ScrollBar {
                policy: channels.contentWidth > channels.width ? ScrollBar.AsNeeded : ScrollBar.AlwaysOff
            }
        }
    }
}

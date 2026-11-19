pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Layouts
import QtQuick.Shapes

// Slide 4 das boas-vindas: o program indo ao mesmo tempo para os destinos, a gravação e o telão.
RowLayout {
    implicitWidth: 548
    spacing: 18

    WelcomeArtFrame {
        Layout.preferredWidth: 200
        radius: 8
        tone: Theme.program
        WelcomeArtLabel {
            anchors.centerIn: parent
            text: qsTr("PROGRAM")
            color: Theme.dangerText
            font.pixelSize: 12
        }
    }

    // A chave que liga o program às quatro saídas.
    Shape {
        Layout.preferredWidth: 34
        Layout.preferredHeight: 184
        preferredRendererType: Shape.CurveRenderer
        ShapePath {
            strokeColor: Theme.accent
            strokeWidth: 2
            fillColor: "transparent"
            PathSvg { path: "M2 92h12M14 20v144M14 20h16M14 68h16M14 116h16M14 164h16" }
        }
    }

    ColumnLayout {
        Layout.fillWidth: true
        spacing: 8

        Repeater {
            model: [
                { name: "YouTube", detail: qsTr("1080p · 6 Mbps"), dot: Theme.program },
                { name: "Facebook", detail: qsTr("720p · 4 Mbps"), dot: Theme.program },
                { name: qsTr("Gravação no computador"), detail: "MP4", dot: Theme.program },
                { name: qsTr("Telão"), detail: qsTr("segundo monitor"), dot: Theme.preview }
            ]

            Rectangle {
                id: row
                required property var modelData
                Layout.fillWidth: true
                implicitHeight: 40
                radius: Theme.radiusControl
                color: Theme.card
                border.color: Theme.cardBorder

                RowLayout {
                    anchors.fill: parent
                    anchors.leftMargin: 12
                    anchors.rightMargin: 12
                    spacing: 10
                    Rectangle { implicitWidth: 8; implicitHeight: 8; radius: 4; color: row.modelData.dot }
                    Text {
                        Layout.fillWidth: true
                        text: row.modelData.name
                        color: Theme.text
                        font.family: Theme.sans
                        font.pixelSize: 12
                        elide: Text.ElideRight
                    }
                    Text {
                        text: row.modelData.detail
                        color: Theme.textSecondary
                        font.family: Theme.sans
                        font.pixelSize: 11
                    }
                }
            }
        }
    }
}

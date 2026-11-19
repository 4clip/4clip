pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Layouts

// Slide 1 das boas-vindas: a tela principal em miniatura (preview, transições, program e a
// grade de inputs).
Rectangle {
    id: art

    readonly property string cameraIcon: "M3 6h13v12H3zM16 10l5-3v10l-5-3z"

    implicitWidth: 548
    implicitHeight: column.implicitHeight + 32
    radius: Theme.radiusWindow
    color: Theme.panel
    border.color: Theme.panelBorder

    component MiniButton: Rectangle {
        property alias text: label.text
        property alias ink: label.color
        Layout.fillWidth: true
        implicitHeight: 26
        radius: 6
        Text {
            id: label
            anchors.centerIn: parent
            font.family: Theme.sans
            font.pixelSize: 10
            font.weight: Font.DemiBold
        }
    }

    ColumnLayout {
        id: column
        x: 16
        y: 16
        width: parent.width - 32
        spacing: 14

        RowLayout {
            Layout.fillWidth: true
            spacing: 10

            ColumnLayout {
                Layout.fillWidth: true
                Layout.preferredWidth: 1
                spacing: 6
                WelcomeArtLabel { text: qsTr("PREVIEW"); color: Theme.success; font.pixelSize: 10 }
                WelcomeArtFrame {
                    Layout.fillWidth: true
                    tone: Theme.preview
                    color: Theme.selected
                    Text {
                        anchors.centerIn: parent
                        text: qsTr("Seja bem-vindo")
                        color: Theme.accentTextStrong
                        font.family: Theme.sans
                        font.pixelSize: 13
                        font.weight: Font.DemiBold
                    }
                }
            }

            ColumnLayout {
                // Largura fixa como no mockup: sem isso a coluna herda fillWidth dos botões e
                // divide a sobra com os monitores na proporção 1 : 70 : 1.
                Layout.fillWidth: false
                Layout.preferredWidth: 70
                Layout.alignment: Qt.AlignTop
                Layout.topMargin: 18
                spacing: 6
                MiniButton { text: qsTr("Quick Play"); ink: Theme.success; color: Theme.quickPlayFill; border.color: Theme.quickPlayBorder }
                MiniButton { text: qsTr("CUT"); ink: Theme.textButton; color: Theme.button; border.color: Theme.fieldBorder }
                MiniButton { text: qsTr("Fade"); ink: Theme.accentTextStrong; color: Theme.selected; border.color: Theme.accent; implicitHeight: 22 }
            }

            ColumnLayout {
                Layout.fillWidth: true
                Layout.preferredWidth: 1
                spacing: 6
                WelcomeArtLabel { text: qsTr("PROGRAM"); color: Theme.dangerText; font.pixelSize: 10 }
                WelcomeArtFrame {
                    Layout.fillWidth: true
                    tone: Theme.program
                    LineIcon {
                        anchors.centerIn: parent
                        size: 30
                        strokeWidth: 1.6
                        color: Theme.textTertiary
                        path: art.cameraIcon
                    }
                }
            }
        }

        GridLayout {
            Layout.fillWidth: true
            columns: 5
            columnSpacing: 8

            Repeater {
                model: [
                    { name: qsTr("Câmera Púlpito"), thumb: Theme.frame, tone: Theme.program },
                    { name: qsTr("Boas-vindas"), thumb: Theme.selected, tone: Theme.preview },
                    { name: qsTr("Câmera Geral"), thumb: Theme.frame, tone: Theme.cardBorder },
                    { name: qsTr("Vinheta"), thumb: Theme.field, tone: Theme.cardBorder },
                    { name: qsTr("Avisos"), thumb: Theme.successBg, tone: Theme.cardBorder }
                ]

                Rectangle {
                    id: mini
                    required property var modelData
                    Layout.fillWidth: true
                    Layout.preferredWidth: 1
                    implicitHeight: 64
                    radius: 6
                    color: Theme.card
                    border.color: mini.modelData.tone
                    clip: true

                    Rectangle {
                        x: 1
                        y: 1
                        width: parent.width - 2
                        height: 40
                        radius: 5
                        color: mini.modelData.thumb
                    }
                    Text {
                        x: 6
                        y: 45
                        width: parent.width - 12
                        text: mini.modelData.name
                        color: Theme.textButton
                        font.family: Theme.sans
                        font.pixelSize: 10
                        elide: Text.ElideRight
                    }
                }
            }
        }
    }
}

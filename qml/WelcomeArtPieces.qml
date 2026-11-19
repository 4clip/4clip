pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Layouts

// Slide 3 das boas-vindas: tipos de input, um overlay por cima do program e as transições.
ColumnLayout {
    implicitWidth: 548
    spacing: 14

    ColumnLayout {
        Layout.fillWidth: true
        spacing: 8
        WelcomeArtLabel { text: qsTr("INPUTS") }
        GridLayout {
            Layout.fillWidth: true
            columns: 4
            columnSpacing: 8
            rowSpacing: 8

            Repeater {
                model: [
                    { name: qsTr("Câmera"), icon: "M3 7h11v10H3zM14 11l7-4v10l-7-4" },
                    { name: qsTr("Vídeo"), icon: "M4 5h16v14H4zM10 9l5 3-5 3z" },
                    { name: qsTr("Imagem"), icon: "M4 5h16v14H4zM4 16l5-5 4 4 3-3 4 4" },
                    { name: qsTr("Slides PDF"), icon: "M4 4h16v12H4zM12 16v4M8 20h8" },
                    { name: qsTr("Título"), icon: "M4 6h16M12 6v12M8 18h8" },
                    { name: qsTr("Lista"), icon: "M8 6h12M8 12h12M8 18h12M4 6h0M4 12h0M4 18h0" },
                    { name: qsTr("Stream SRT"), icon: "M5 12a7 7 0 0 1 14 0M8 12a4 4 0 0 1 8 0M12 12v8" },
                    { name: qsTr("Tela"), icon: "M3 5h18v12H3zM8 21h8M12 17v4" }
                ]

                WelcomeArtTile {
                    required property var modelData
                    Layout.fillWidth: true
                    Layout.preferredWidth: 1
                    implicitHeight: 54
                    iconPath: modelData.icon
                    title: modelData.name
                }
            }
        }
    }

    RowLayout {
        Layout.fillWidth: true
        spacing: 14

        ColumnLayout {
            Layout.fillWidth: true
            spacing: 8
            WelcomeArtLabel { text: qsTr("OVERLAYS POR CIMA") }
            WelcomeArtFrame {
                Layout.fillWidth: true
                radius: 8
                frameWidth: 1
                tone: Theme.program
                clip: true

                Rectangle {
                    x: 12
                    anchors.bottom: parent.bottom
                    anchors.bottomMargin: 12
                    width: lowerThird.implicitWidth + 23
                    height: lowerThird.implicitHeight + 12
                    radius: 4
                    color: Theme.selected
                    Rectangle { width: 3; height: parent.height; color: Theme.accent }
                    Column {
                        id: lowerThird
                        x: 13
                        anchors.verticalCenter: parent.verticalCenter
                        Text {
                            text: qsTr("[Nome do pregador]")
                            color: Theme.strongText
                            font.family: Theme.sans
                            font.pixelSize: 11
                            font.weight: Font.DemiBold
                        }
                        Text {
                            text: qsTr("[Tema da mensagem]")
                            color: Theme.accentTextStrong
                            font.family: Theme.sans
                            font.pixelSize: 9
                        }
                    }
                }
                Rectangle {
                    anchors.right: parent.right
                    anchors.top: parent.top
                    anchors.margins: 10
                    width: logo.implicitWidth + 12
                    height: logo.implicitHeight + 6
                    radius: 4
                    color: Theme.button
                    Text {
                        id: logo
                        anchors.centerIn: parent
                        text: qsTr("LOGO")
                        color: Theme.textButton
                        font.family: Theme.sans
                        font.pixelSize: 9
                        font.weight: Font.Bold
                        font.letterSpacing: 1
                    }
                }
            }
        }

        ColumnLayout {
            Layout.fillWidth: false // 160 px fixos; a sobra vai para os overlays
            Layout.preferredWidth: 160
            Layout.alignment: Qt.AlignTop
            spacing: 8
            WelcomeArtLabel { text: qsTr("TRANSIÇÕES") }
            GridLayout {
                Layout.fillWidth: true
                columns: 2
                columnSpacing: 6
                rowSpacing: 6

                Repeater {
                    model: [
                        { name: qsTr("Fade"), time: qsTr("0,5 s"), chosen: true },
                        { name: qsTr("Merge"), time: qsTr("1,0 s"), chosen: false },
                        { name: qsTr("Wipe"), time: qsTr("0,8 s"), chosen: false },
                        { name: qsTr("Stinger"), time: qsTr("vídeo"), chosen: false }
                    ]

                    WelcomeArtTile {
                        required property var modelData
                        Layout.fillWidth: true
                        Layout.preferredWidth: 1
                        implicitHeight: 38
                        title: modelData.name
                        detail: modelData.time
                        ink: Theme.text
                        color: modelData.chosen ? Theme.selected : Theme.button
                        border.color: modelData.chosen ? Theme.accent : Theme.fieldBorder
                    }
                }
            }
        }
    }
}

pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Layouts

// Slide 5 das boas-vindas: o celular com o 4clip Remoto e os outros jeitos de controlar.
RowLayout {
    implicitWidth: 548
    spacing: 28

    Item { Layout.fillWidth: true }

    // Celular desenhado: tela do program e os botões do app.
    Rectangle {
        implicitWidth: 150
        implicitHeight: 290
        radius: 26
        color: Theme.window
        border.width: 2
        border.color: Theme.fieldBorder

        ColumnLayout {
            x: 10
            y: 16
            width: parent.width - 20
            spacing: 8

            Text {
                Layout.alignment: Qt.AlignHCenter
                text: "4clip Remoto"
                color: Theme.textSecondary
                font.family: Theme.sans
                font.pixelSize: 10
            }
            Rectangle {
                Layout.fillWidth: true
                implicitHeight: 60
                radius: 6
                color: Theme.frame
                border.width: 2
                border.color: Theme.program
            }
            GridLayout {
                Layout.fillWidth: true
                columns: 2
                columnSpacing: 5
                rowSpacing: 5

                Repeater {
                    model: [
                        { name: qsTr("CUT"), fill: Theme.button },
                        { name: qsTr("Quick Play"), fill: Theme.quickPlayFill },
                        { name: qsTr("Câmera 1"), fill: Theme.button },
                        { name: qsTr("Câmera 2"), fill: Theme.button },
                        { name: qsTr("Overlay 1"), fill: Theme.selected },
                        { name: qsTr("FTB"), fill: Theme.button }
                    ]

                    WelcomeArtTile {
                        required property var modelData
                        Layout.fillWidth: true
                        Layout.preferredWidth: 1
                        implicitHeight: 34
                        radius: 6
                        title: modelData.name
                        titleSize: 9
                        color: modelData.fill
                        border.color: Theme.fieldBorder
                    }
                }
            }
        }
    }

    ColumnLayout {
        spacing: 10

        Repeater {
            model: [
                { name: qsTr("App 4clip Remoto"), detail: qsTr("iPhone e Android"), icon: "M8 3h8v18H8zM11 18h2" },
                { name: "Stream Deck", detail: qsTr("pelo Companion"), icon: "M4 5h16v14H4zM9 5v14M15 5v14M4 12h16" },
                { name: qsTr("Pads MIDI"), detail: qsTr("qualquer controlador"), icon: "M4 6h16v12H4zM8 10h2v2H8zM14 10h2v2h-2z" },
                { name: qsTr("Atalhos do teclado"), detail: qsTr("Espaço, 1 a 9, F9…"), icon: "M3 7h18v10H3zM7 11h0M11 11h0M15 11h0M8 14h8" }
            ]

            Rectangle {
                id: way
                required property var modelData
                implicitWidth: 220
                implicitHeight: 52
                radius: Theme.radiusCard
                color: Theme.card
                border.color: Theme.cardBorder

                RowLayout {
                    anchors.fill: parent
                    anchors.leftMargin: 12
                    anchors.rightMargin: 12
                    spacing: 10

                    Rectangle {
                        implicitWidth: 30
                        implicitHeight: 30
                        radius: 7
                        color: Theme.selected
                        LineIcon {
                            anchors.centerIn: parent
                            size: 16
                            strokeWidth: 1.8
                            path: way.modelData.icon
                        }
                    }
                    ColumnLayout {
                        Layout.fillWidth: true
                        spacing: 1
                        Text {
                            Layout.fillWidth: true
                            text: way.modelData.name
                            color: Theme.text
                            font.family: Theme.sans
                            font.pixelSize: 12
                            font.weight: Font.DemiBold
                        }
                        Text {
                            Layout.fillWidth: true
                            text: way.modelData.detail
                            color: Theme.textSecondary
                            font.family: Theme.sans
                            font.pixelSize: 11
                        }
                    }
                }
            }
        }
    }

    Item { Layout.fillWidth: true }
}

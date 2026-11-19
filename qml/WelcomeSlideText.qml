pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Layouts

// Coluna de texto de um slide das boas-vindas: rótulo, título, texto, os três pontos e, no
// último slide, o aviso de que o tour usa um preset de treino.
ColumnLayout {
    id: column

    required property var slide
    property bool last: false

    spacing: 0

    WelcomeArtLabel { text: column.slide.kicker }

    Text {
        Layout.fillWidth: true
        Layout.topMargin: 10
        text: column.slide.title
        color: Theme.text
        font.family: Theme.sans
        font.pixelSize: 28
        font.weight: Font.Bold
        font.letterSpacing: -0.4
        lineHeight: 1.2
        wrapMode: Text.WordWrap
        Accessible.role: Accessible.Heading
        Accessible.name: text
    }

    Text {
        Layout.fillWidth: true
        Layout.topMargin: 14
        text: column.slide.body
        color: Theme.textSecondary
        font.family: Theme.sans
        font.pixelSize: 14
        lineHeight: 1.3
        wrapMode: Text.WordWrap
    }

    ColumnLayout {
        Layout.fillWidth: true
        Layout.topMargin: 22
        spacing: 10

        Repeater {
            model: column.slide.points

            RowLayout {
                id: point
                required property string modelData
                Layout.fillWidth: true
                spacing: 10

                Rectangle {
                    Layout.alignment: Qt.AlignTop
                    Layout.topMargin: 1
                    implicitWidth: 18
                    implicitHeight: 18
                    radius: 9
                    color: Theme.selected
                    LineIcon {
                        anchors.centerIn: parent
                        size: 11
                        strokeWidth: 3
                        path: "M5 12l5 5 9-10"
                    }
                }
                Text {
                    Layout.fillWidth: true
                    text: point.modelData
                    color: Theme.textButton
                    font.family: Theme.sans
                    font.pixelSize: 13
                    lineHeight: 1.2
                    wrapMode: Text.WordWrap
                }
            }
        }
    }

    Item { Layout.fillHeight: true }

    Rectangle {
        Layout.fillWidth: true
        visible: column.last
        implicitHeight: tip.implicitHeight + 28
        radius: Theme.radiusCard
        color: Theme.selected
        border.color: Theme.chipActive

        LineIcon {
            id: playIcon
            x: 16
            y: 15
            path: "M12 3a9 9 0 1 0 0.01 0zM10 8l6 4-6 4z"
            strokeWidth: 1.8
        }
        Text {
            id: tip
            anchors.left: playIcon.right
            anchors.leftMargin: 12
            anchors.right: parent.right
            anchors.rightMargin: 16
            anchors.verticalCenter: parent.verticalCenter
            textFormat: Text.StyledText
            text: qsTr("O tour usa um <font color=\"%1\"><b>preset de treino</b></font>: nada vai ao ar e nenhum preset seu é alterado. Leva uns 5 minutos.").arg(Theme.strongText)
            color: Theme.accentTextStrong
            font.family: Theme.sans
            font.pixelSize: 12
            lineHeight: 1.2
            wrapMode: Text.WordWrap
        }
    }
}

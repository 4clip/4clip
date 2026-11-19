import QtQuick
import QtQuick.Layouts

// Slide 2 das boas-vindas: preview → CUT → program, e o lembrete de que só o program vai ao ar.
ColumnLayout {
    implicitWidth: 548
    spacing: 18

    component Monitor: ColumnLayout {
        property alias label: monitorLabel.text
        property alias labelColor: monitorLabel.color
        property alias tone: monitorFrame.tone
        property alias fill: monitorFrame.color
        property alias title: titleText.text
        property alias titleColor: titleText.color
        property alias caption: captionText.text

        Layout.fillWidth: true
        Layout.preferredWidth: 1
        spacing: 8

        WelcomeArtLabel { id: monitorLabel }
        WelcomeArtFrame {
            id: monitorFrame
            Layout.fillWidth: true
            radius: 8
            Column {
                anchors.centerIn: parent
                spacing: 4
                Text {
                    id: titleText
                    anchors.horizontalCenter: parent.horizontalCenter
                    font.family: Theme.sans
                    font.pixelSize: 14
                    font.weight: Font.DemiBold
                }
                Text {
                    id: captionText
                    anchors.horizontalCenter: parent.horizontalCenter
                    color: Theme.textSecondary
                    font.family: Theme.sans
                    font.pixelSize: 11
                }
            }
        }
    }

    RowLayout {
        Layout.fillWidth: true
        spacing: 14

        Monitor {
            label: qsTr("1 · PREVIEW")
            labelColor: Theme.success
            tone: Theme.preview
            fill: Theme.selected
            title: qsTr("Câmera Púlpito")
            titleColor: Theme.accentTextStrong
            caption: qsTr("só você vê")
        }

        ColumnLayout {
            Layout.alignment: Qt.AlignVCenter
            Layout.topMargin: 22
            spacing: 6
            WelcomeArtLabel { Layout.alignment: Qt.AlignHCenter; text: qsTr("2 · CUT"); color: Theme.accentText }
            LineIcon {
                Layout.alignment: Qt.AlignHCenter
                size: 40
                strokeWidth: 1.2
                path: "M1 12h17M14 8.5l4 3.5-4 3.5"
            }
        }

        Monitor {
            label: qsTr("3 · PROGRAM")
            labelColor: Theme.dangerText
            tone: Theme.program
            title: qsTr("No ar")
            titleColor: Theme.text
            caption: qsTr("transmissão, gravação e telão")
        }
    }

    Rectangle {
        Layout.fillWidth: true
        implicitHeight: note.implicitHeight + 24
        radius: Theme.radiusCard
        color: Theme.card
        border.color: Theme.cardBorder
        Text {
            id: note
            x: 14
            width: parent.width - 28
            anchors.verticalCenter: parent.verticalCenter
            textFormat: Text.StyledText
            text: qsTr("Errou o preview? Sem problema: troque à vontade. Só o que está no <font color=\"%1\"><b>program</b></font> vai para o telão e para a transmissão.").arg(Theme.dangerText)
            color: Theme.textSecondary
            font.family: Theme.sans
            font.pixelSize: 12
            lineHeight: 1.2
            wrapMode: Text.WordWrap
        }
    }
}

import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

// Topo da faixa de input: chip do número (como no cartão) e nome num botão plano que abre
// "Som de %1"; embaixo, quando o som sai ("Segue o vídeo" ou, em âmbar, "Sempre ligado").
ColumnLayout {
    id: header

    property int number
    property string name
    property bool alwaysOn: false
    signal clicked

    spacing: 0

    TButton {
        id: button
        Layout.fillWidth: true
        implicitHeight: 28
        leftPadding: 2
        rightPadding: 2
        fill: "transparent"
        stroke: "transparent"
        Accessible.name: qsTr("Som de %1").arg(header.name)
        ToolTip.visible: hovered
        ToolTip.delay: 600
        ToolTip.text: qsTr("Som de %1").arg(header.name)
        onClicked: header.clicked()

        contentItem: RowLayout {
            spacing: 3
            Rectangle {
                implicitWidth: 18
                implicitHeight: 18
                radius: 4
                color: Theme.videoOverlay
                Text {
                    anchors.centerIn: parent
                    text: header.number
                    color: Theme.videoLabel
                    font.family: Theme.mono
                    font.pixelSize: 10
                }
            }
            Text {
                Layout.fillWidth: true
                text: header.name
                color: Theme.text
                font.family: Theme.sans
                font.pixelSize: 11
                font.weight: Font.DemiBold
                elide: Text.ElideRight
            }
        }
    }
    Text {
        Layout.fillWidth: true
        Layout.preferredHeight: 13
        text: header.alwaysOn ? qsTr("Sempre ligado") : qsTr("Segue o vídeo")
        color: header.alwaysOn ? Theme.warningText : Theme.textTertiary
        font.family: Theme.sans
        font.pixelSize: 10
        horizontalAlignment: Text.AlignHCenter
        elide: Text.ElideRight
    }
}

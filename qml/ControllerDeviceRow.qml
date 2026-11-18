import QtQuick
import QtQuick.Layouts

// Um controlador na lista "Controladores detectados": nome, modelo, situação e o que fazer.
Rectangle {
    id: row

    property string name: ""
    property string model: ""
    property string status: ""
    property bool connected: false
    property string detail: ""

    implicitHeight: body.implicitHeight + 24
    radius: Theme.radiusCard
    color: Theme.card
    border.color: Theme.cardBorder

    RowLayout {
        id: body
        anchors.fill: parent
        anchors.margins: 12
        spacing: 14

        Column {
            Layout.preferredWidth: 220
            spacing: 2
            Text {
                width: parent.width
                text: row.name
                color: Theme.text
                font.family: Theme.sans
                font.pixelSize: 13
                font.weight: Font.DemiBold
                elide: Text.ElideRight
            }
            Text {
                width: parent.width
                text: row.model
                color: Theme.textTertiary
                font.family: Theme.sans
                font.pixelSize: 11
                elide: Text.ElideRight
            }
        }

        RowLayout {
            Layout.preferredWidth: 150
            spacing: 6
            Rectangle {
                implicitWidth: 8
                implicitHeight: 8
                radius: 4
                color: row.connected ? Theme.success : Theme.warning
            }
            Text {
                Layout.fillWidth: true
                text: row.status
                color: row.connected ? Theme.success : Theme.warningText
                font.family: Theme.sans
                font.pixelSize: 12
                font.weight: Font.DemiBold
                elide: Text.ElideRight
            }
        }

        Text {
            Layout.fillWidth: true
            text: row.detail
            color: Theme.textSecondary
            font.family: Theme.sans
            font.pixelSize: 12
            wrapMode: Text.WordWrap
        }
    }
}

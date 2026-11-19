import QtQuick
import QtQuick.Layouts

// Bloco das ilustrações das boas-vindas: ícone (opcional) e uma ou duas linhas de texto.
Rectangle {
    id: tile

    property string iconPath: ""
    property string title
    property string detail: ""
    property color ink: Theme.textButton
    property int titleSize: 11

    radius: Theme.radiusControl
    color: Theme.card
    border.color: Theme.cardBorder

    ColumnLayout {
        anchors.centerIn: parent
        width: parent.width - 8
        spacing: 3

        LineIcon {
            Layout.alignment: Qt.AlignHCenter
            visible: tile.iconPath.length > 0
            path: tile.iconPath
        }
        Text {
            Layout.fillWidth: true
            horizontalAlignment: Text.AlignHCenter
            text: tile.title
            color: tile.ink
            font.family: Theme.sans
            font.pixelSize: tile.titleSize
            font.weight: tile.detail.length > 0 ? Font.DemiBold : Font.Normal
            elide: Text.ElideRight
        }
        Text {
            Layout.fillWidth: true
            visible: tile.detail.length > 0
            horizontalAlignment: Text.AlignHCenter
            text: tile.detail
            color: Theme.textSecondary
            font.family: Theme.sans
            font.pixelSize: 9
            elide: Text.ElideRight
        }
    }
}

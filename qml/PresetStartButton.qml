import QtQuick
import QtQuick.Layouts

// Cartão da coluna "Começar" (preset vazio, abrir arquivo, modelos): título, descrição e tags.
Rectangle {
    id: button

    property string title
    property string caption
    property var tags: []
    signal clicked

    Layout.fillWidth: true
    implicitHeight: Math.max(52, info.implicitHeight + 20)
    radius: Theme.radiusControl
    color: hover.hovered ? Theme.button : Theme.card
    border.color: Theme.cardBorder
    activeFocusOnTab: true
    Accessible.role: Accessible.Button
    Accessible.name: title
    Accessible.description: caption

    Keys.onReturnPressed: clicked()
    Keys.onSpacePressed: clicked()

    ColumnLayout {
        id: info
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.verticalCenter: parent.verticalCenter
        anchors.margins: 12
        spacing: 4

        Text {
            text: button.title
            color: Theme.text
            font.family: Theme.sans
            font.pixelSize: 13
            font.weight: Font.DemiBold
        }
        Text {
            Layout.fillWidth: true
            text: button.caption
            color: Theme.textSecondary
            font.family: Theme.sans
            font.pixelSize: 12
            wrapMode: Text.WordWrap
        }
        Text {
            Layout.fillWidth: true
            visible: button.tags.length > 0
            text: button.tags.join(" · ")
            color: Theme.accentText
            font.family: Theme.sans
            font.pixelSize: 11
            wrapMode: Text.WordWrap
        }
    }

    HoverHandler { id: hover; cursorShape: Qt.PointingHandCursor }
    TapHandler { onTapped: button.clicked() }
    Rectangle {
        anchors.fill: parent
        radius: parent.radius
        color: "transparent"
        border.color: Theme.accentText
        border.width: 2
        visible: button.activeFocus
    }
}

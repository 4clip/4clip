import QtQuick
import QtQuick.Controls.Basic

// Ícone "i" com a dica de um campo. A dica aparece ao passar o mouse ou ao chegar
// pelo Tab. Use para explicações; texto fixo embaixo do campo é só para estado
// (erro, lista vazia, contagem).
Rectangle {
    id: tip

    property string text

    readonly property bool showing: hover.hovered || activeFocus

    implicitWidth: 16
    implicitHeight: 16
    radius: 8
    color: showing ? Theme.selected : "transparent"
    border.color: showing ? Theme.accentText : Theme.textTertiary
    border.width: 1
    activeFocusOnTab: true

    Accessible.role: Accessible.StaticText
    Accessible.name: qsTr("Dica")
    Accessible.description: text

    Text {
        anchors.centerIn: parent
        text: "i"
        color: tip.showing ? Theme.accentTextStrong : Theme.textSecondary
        font.family: Theme.sans
        font.pixelSize: 10
        font.weight: Font.Bold
    }

    HoverHandler {
        id: hover
        cursorShape: Qt.WhatsThisCursor
    }

    ToolTip {
        parent: tip
        visible: tip.showing && tip.text.length > 0
        delay: 250
        padding: 10

        contentItem: Text {
            text: tip.text
            width: Math.min(implicitWidth, 300)
            color: Theme.text
            font.family: Theme.sans
            font.pixelSize: 12
            wrapMode: Text.WordWrap
        }

        background: Rectangle {
            radius: Theme.radiusControl
            color: Theme.card
            border.color: Theme.fieldBorder
        }
    }
}

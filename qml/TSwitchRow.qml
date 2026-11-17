import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

// Linha com título, dica e interruptor à direita (padrão das configurações do mockup).
Rectangle {
    id: row

    property string title
    property string hint: ""
    property bool checked: false
    signal toggled(bool checked)

    implicitHeight: content.implicitHeight + 20
    radius: Theme.radiusControl
    color: Theme.card
    border.color: Theme.cardBorder

    RowLayout {
        id: content
        anchors.fill: parent
        anchors.leftMargin: 12
        anchors.rightMargin: 12
        spacing: 12

        Column {
            Layout.fillWidth: true
            spacing: 2
            Text {
                width: parent.width
                text: row.title
                color: Theme.text
                font.family: Theme.sans
                font.pixelSize: 13
                font.weight: Font.DemiBold
                wrapMode: Text.WordWrap
            }
            Text {
                visible: row.hint.length > 0
                width: parent.width
                text: row.hint
                color: Theme.textSecondary
                font.family: Theme.sans
                font.pixelSize: 12
                wrapMode: Text.WordWrap
            }
        }

        Switch {
            id: toggle
            padding: 0
            spacing: 0
            Layout.preferredWidth: 40
            checked: row.checked
            Accessible.name: row.title
            onToggled: row.toggled(checked)

            indicator: Rectangle {
                x: 0
                y: (toggle.height - height) / 2
                implicitWidth: 40
                implicitHeight: 24
                radius: 12
                color: toggle.checked ? Theme.accent : "#3A3F4A"
                border.color: toggle.visualFocus ? Theme.accentText : "transparent"
                border.width: 2

                Rectangle {
                    width: 18
                    height: 18
                    radius: 9
                    y: 3
                    x: toggle.checked ? parent.width - width - 3 : 3
                    color: "#FFFFFF"
                    Behavior on x { NumberAnimation { duration: 120 } }
                }
            }
            contentItem: Item {}
        }
    }
}

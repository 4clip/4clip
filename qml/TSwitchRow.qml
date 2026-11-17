import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

// Linha com título (dica no ícone "i") e interruptor à direita, padrão das configurações do mockup.
Rectangle {
    id: row

    property string title
    property string info: ""
    property bool checked: false
    signal toggled(bool checked)

    implicitHeight: Math.max(44, content.implicitHeight + 20)
    radius: Theme.radiusControl
    color: Theme.card
    border.color: Theme.cardBorder

    RowLayout {
        id: content
        anchors.fill: parent
        anchors.leftMargin: 12
        anchors.rightMargin: 12
        spacing: 12

        RowLayout {
            Layout.fillWidth: true
            spacing: 6

            Text {
                text: row.title
                color: Theme.text
                font.family: Theme.sans
                font.pixelSize: 13
                font.weight: Font.DemiBold
            }
            InfoTip {
                visible: row.info.length > 0
                text: row.info
            }
            Item { Layout.fillWidth: true }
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

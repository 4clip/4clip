pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Layouts

// "O que mudou" de uma versão: uma novidade por linha, num cartão.
Rectangle {
    id: card

    property var lines: []

    implicitHeight: column.implicitHeight + 24
    radius: Theme.radiusCard
    color: Theme.card
    border.color: Theme.cardBorder

    ColumnLayout {
        id: column
        x: 12
        y: 12
        width: parent.width - 24
        spacing: 6

        Repeater {
            model: card.lines

            Text {
                required property string modelData
                Layout.fillWidth: true
                text: qsTr("• %1").arg(modelData)
                color: Theme.textButton
                font.family: Theme.sans
                font.pixelSize: 13
                lineHeight: 1.2
                wrapMode: Text.WordWrap
                textFormat: Text.PlainText
            }
        }
    }
}

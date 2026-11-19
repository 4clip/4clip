pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Layouts

// Um bloco de fato (título e linhas curtas) com fio fino de 1 px em cima, como no protótipo da loja.
ColumnLayout {
    id: fact

    property string title
    property var lines: []

    spacing: 4

    Rectangle {
        Layout.fillWidth: true
        implicitHeight: 1
        color: Theme.cardBorder
    }
    Text {
        text: fact.title
        color: Theme.textTertiary
        font.family: Theme.sans
        font.pixelSize: 11
        font.weight: Font.DemiBold
    }

    Repeater {
        model: fact.lines.filter(line => line.length > 0)

        Text {
            required property string modelData
            Layout.fillWidth: true
            text: modelData
            color: Theme.text
            font.family: Theme.sans
            font.pixelSize: 12
            wrapMode: Text.WordWrap
        }
    }
}

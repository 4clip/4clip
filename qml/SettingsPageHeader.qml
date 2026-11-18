import QtQuick
import QtQuick.Layouts

// Título e descrição no topo de uma página das Configurações.
ColumnLayout {
    id: header

    property string title
    property string description

    spacing: 4

    Text {
        text: header.title
        color: Theme.text
        font.family: Theme.sans
        font.pixelSize: 20
        font.weight: Font.DemiBold
    }
    Text {
        Layout.fillWidth: true
        text: header.description
        color: Theme.textSecondary
        font.family: Theme.sans
        font.pixelSize: 13
        wrapMode: Text.WordWrap
    }
}

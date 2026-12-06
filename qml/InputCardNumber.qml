import QtQuick

// Número do input no canto da miniatura do cartão; aceso quando o cartão está selecionado.
Rectangle {
    id: root

    property int number: 0
    property bool selected: false

    width: 20
    height: 20
    radius: 4
    color: selected ? Theme.primary : Theme.videoOverlay

    Text {
        anchors.centerIn: parent
        text: root.number
        color: root.selected ? Theme.textOnStrong : Theme.videoLabel
        font.family: Theme.mono
        font.pixelSize: 11
        font.weight: Font.DemiBold
    }
}

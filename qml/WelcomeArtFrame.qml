import QtQuick

// Monitor 16:9 das ilustrações das boas-vindas: borda de preview, program ou neutra, com o
// conteúdo centralizado (texto ou ícone) dentro.
Rectangle {
    id: frame

    property color tone: Theme.cardBorder
    property real frameWidth: 2
    default property alias content: inner.data

    implicitHeight: Math.round(width * 9 / 16)
    radius: 6
    color: Theme.frame
    border.width: frameWidth
    border.color: tone

    Item {
        id: inner
        anchors.fill: parent
    }
}

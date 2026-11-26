import QtQuick

// Relógio desenhado com retângulos (como a GearIcon): nítido em qualquer tamanho e com a cor
// do Theme, sem depender de um glifo que a fonte pode não ter.
Item {
    id: clock

    property real size: 14
    property color color: Theme.textSecondary

    readonly property real stroke: Math.max(1.2, size * 0.11)

    implicitWidth: size
    implicitHeight: size

    Rectangle {
        anchors.fill: parent
        radius: width / 2
        color: "transparent"
        border.color: clock.color
        border.width: clock.stroke
        antialiasing: true
    }
    // Ponteiro das horas (para cima) e dos minutos (para a direita), saindo do centro.
    Rectangle {
        x: (clock.size - width) / 2
        y: clock.size * 0.24
        width: clock.stroke
        height: clock.size / 2 - y + clock.stroke / 2
        radius: width / 2
        color: clock.color
        antialiasing: true
    }
    Rectangle {
        x: (clock.size - clock.stroke) / 2
        y: (clock.size - height) / 2
        width: clock.size * 0.28 + clock.stroke / 2
        height: clock.stroke
        radius: height / 2
        color: clock.color
        antialiasing: true
    }
}

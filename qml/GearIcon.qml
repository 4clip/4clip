pragma ComponentBehavior: Bound

import QtQuick

// Engrenagem desenhada com retângulos (como a BrandMark): nítida em qualquer tamanho e com a
// cor do Theme, sem depender de um glifo que a fonte pode não ter.
Item {
    id: gear

    property real size: 16
    property color color: Theme.textSecondary
    property color hole: Theme.button // o fundo onde a engrenagem está

    readonly property int teethPairs: 4 // 8 dentes: 4 barras cruzando o centro
    readonly property real toothThickness: size * 0.22
    readonly property real bodyRatio: 0.7
    readonly property real holeRatio: 0.3

    implicitWidth: size
    implicitHeight: size

    Repeater {
        model: gear.teethPairs

        Rectangle {
            required property int index

            anchors.centerIn: parent
            width: gear.size
            height: gear.toothThickness
            radius: height * 0.3
            color: gear.color
            rotation: index * 180 / gear.teethPairs
            antialiasing: true
        }
    }
    Rectangle {
        anchors.centerIn: parent
        width: gear.size * gear.bodyRatio
        height: width
        radius: width / 2
        color: gear.color
    }
    Rectangle {
        anchors.centerIn: parent
        width: gear.size * gear.holeRatio
        height: width
        radius: width / 2
        color: gear.hole
    }
}

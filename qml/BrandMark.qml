import QtQuick

// Marca do Take: "T" arredondado com o ponto de tally. Desenhada com retângulos para ficar
// nítida em qualquer tamanho e seguir o Theme. Mesmo desenho de design/logo/take-mark.svg.
Item {
    id: mark

    property real markHeight: 18

    // Medidas do desenho original (take-mark.svg): caixa de 74 × 63, traço de 18.
    readonly property real designWidth: 74
    readonly property real designHeight: 63
    readonly property real designStroke: 18
    readonly property real designBarWidth: 66
    readonly property real designStemX: 24
    readonly property real designDotX: 56
    readonly property real designDotY: 45
    readonly property real unit: markHeight / designHeight

    implicitWidth: designWidth * unit
    implicitHeight: markHeight

    Rectangle {
        width: mark.designBarWidth * mark.unit
        height: mark.designStroke * mark.unit
        radius: height / 2
        color: Theme.text
    }
    Rectangle {
        x: mark.designStemX * mark.unit
        width: mark.designStroke * mark.unit
        height: mark.markHeight
        radius: width / 2
        color: Theme.text
    }
    Rectangle {
        x: mark.designDotX * mark.unit
        y: mark.designDotY * mark.unit
        width: mark.designStroke * mark.unit
        height: width
        radius: width / 2
        color: Theme.program
    }
}

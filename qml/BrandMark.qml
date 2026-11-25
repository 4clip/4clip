import QtQuick

// Marca do 4clip: um "a" (anel e haste) com o ponto de tally. Desenhada com retângulos para ficar
// nítida em qualquer tamanho e seguir o Theme. Mesmo desenho de design/logo/fourclip-mark.svg.
Item {
    id: mark

    property real markHeight: 18

    // Medidas do desenho original (fourclip-mark.svg): caixa de 85 × 64, traço de 18.
    readonly property real designWidth: 85
    readonly property real designHeight: 64
    readonly property real designStroke: 18
    readonly property real designRingSize: 62
    readonly property real designStemX: 44
    readonly property real designStemHeight: 62
    readonly property real designDotX: 67
    readonly property real designDotY: 46
    readonly property real unit: markHeight / designHeight

    implicitWidth: designWidth * unit
    implicitHeight: markHeight

    Rectangle {
        width: mark.designRingSize * mark.unit
        height: width
        radius: width / 2
        color: "transparent"
        border.width: mark.designStroke * mark.unit
        border.color: Theme.text
    }
    Rectangle {
        x: mark.designStemX * mark.unit
        width: mark.designStroke * mark.unit
        height: mark.designStemHeight * mark.unit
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

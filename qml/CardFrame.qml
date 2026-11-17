pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Shapes

// Moldura desenhada POR CIMA do conteúdo de um cartão: pinta a cor de fora nos cantos de
// cima (o pedaço entre o canto reto e a curva) e redesenha a borda. Assim imagens
// retangulares, como miniaturas de vídeo, respeitam o raio sem máscara por efeito de
// shader, que não existe no renderizador por software do Qt Quick.
Item {
    id: frame

    property real radius: Theme.radiusCard
    property color outsideColor: Theme.panel
    property color borderColor: Theme.cardBorder
    property real borderWidth: 1

    // Canto de cima: quadrado de lado `radius` menos o quarto de círculo.
    component Corner: Shape {
        id: corner

        property bool atRight: false

        width: frame.radius
        height: frame.radius
        x: atRight ? frame.width - width : 0
        preferredRendererType: Shape.CurveRenderer

        ShapePath {
            strokeWidth: 0
            strokeColor: "transparent"
            fillColor: frame.outsideColor
            startX: corner.atRight ? frame.radius : 0
            startY: 0

            PathLine { x: corner.atRight ? 0 : frame.radius; y: 0 }
            PathArc {
                x: corner.atRight ? frame.radius : 0
                y: frame.radius
                radiusX: frame.radius
                radiusY: frame.radius
                direction: corner.atRight ? PathArc.Clockwise : PathArc.Counterclockwise
            }
            PathLine { x: corner.atRight ? frame.radius : 0; y: 0 }
        }
    }

    Corner {}
    Corner { atRight: true }

    Rectangle {
        anchors.fill: parent
        radius: frame.radius
        color: "transparent"
        border.width: frame.borderWidth
        border.color: frame.borderColor
    }
}

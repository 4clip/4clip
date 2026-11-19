import QtQuick
import QtQuick.Shapes

// Ícone de traço desenhado de um caminho SVG na caixa 24 × 24 (como os ícones dos mockups),
// na cor do Theme e nítido em qualquer tamanho.
Item {
    id: icon

    property string path
    property real size: 18
    property color color: Theme.accentText
    property real strokeWidth: 1.7

    implicitWidth: size
    implicitHeight: size

    Shape {
        width: 24
        height: 24
        scale: icon.size / 24
        transformOrigin: Item.TopLeft
        preferredRendererType: Shape.CurveRenderer

        ShapePath {
            strokeColor: icon.color
            strokeWidth: icon.strokeWidth
            fillColor: "transparent"
            capStyle: ShapePath.RoundCap
            joinStyle: ShapePath.RoundJoin
            PathSvg { path: icon.path }
        }
    }
}

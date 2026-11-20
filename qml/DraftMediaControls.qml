pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Layouts
import QtQuick.Shapes

// Controles do vídeo na prévia do "Adicionar input" (AddVideo.dc.html): tocar/pausar, voltar ao
// início e "tempo / duração". Agem só no vídeo do rascunho (App.draftPreview.media), nunca num
// input do projeto. Ligados quando o motor já informou a mídia (`ready`); no motor simulado, que
// não toca vídeo, ficam desligados. O ponto de entrada do mockup ainda não existe no formulário,
// então "voltar" leva ao início do arquivo (e deixa pausado, como no mockup).
RowLayout {
    id: root

    readonly property var media: App.draftPreview.media

    spacing: 8

    IconButton {
        iconPath: root.media.playing ? "M7 5h4v14H7zM13 5h4v14h-4z" : "M7 4l13 8-13 8z"
        accessibleName: root.media.playing ? qsTr("Pausar") : qsTr("Tocar no preview")
        onClicked: root.media.playPause()
    }
    IconButton {
        iconPath: "M6 5v14h2V5zM18 5l-9 7 9 7z"
        accessibleName: qsTr("Voltar ao início")
        onClicked: root.media.restart()
    }
    Item { Layout.fillWidth: true }
    Text {
        visible: root.media.durationText.length > 0
        text: root.media.elapsedText
        color: Theme.text
        font.family: Theme.mono
        font.pixelSize: 12
    }
    Text {
        visible: root.media.durationText.length > 0
        //: Duração do vídeo, logo depois do tempo tocado: "0:07 / 0:18".
        text: qsTr("/ %1").arg(root.media.durationText)
        color: Theme.textSecondary
        font.family: Theme.mono
        font.pixelSize: 12
    }

    // Botão de ícone 36 × 36 no estilo do TButton; o desenho vem de um caminho SVG 24 × 24.
    component IconButton: TButton {
        id: button

        property string iconPath
        property string accessibleName

        enabled: root.media.ready
        implicitWidth: 36
        implicitHeight: 36
        leftPadding: 0
        rightPadding: 0
        Accessible.name: accessibleName

        Shape {
            anchors.centerIn: parent
            width: 24
            height: 24
            scale: 16 / 24
            preferredRendererType: Shape.CurveRenderer

            ShapePath {
                strokeWidth: 0
                strokeColor: "transparent"
                fillColor: Theme.text
                PathSvg { path: button.iconPath }
            }
        }
    }
}

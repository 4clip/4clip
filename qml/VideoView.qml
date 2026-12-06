import QtQuick

// Quadro de vídeo de um input. Etapa 1: placeholder com o conteúdo simulado.
// Etapa 2: troca pelo item que desenha a fonte da libobs (obs_display).
Rectangle {
    id: root

    property int inputId: -1
    property bool compact: false
    readonly property var input: visible && inputId >= 0 ? App.inputs.get(inputId) : null
    // Quadro de input de plugin: muda a cada tela (dataChanged), por isso não vem de `input`.
    property string frame: ""

    function refreshFrame() {
        frame = visible && inputId >= 0 ? App.inputs.frameOf(inputId) : ""
    }

    onInputIdChanged: refreshFrame()
    onVisibleChanged: refreshFrame()
    Component.onCompleted: refreshFrame()

    // Só o quadro do plugin interessa: o tempo dos vídeos muda várias vezes por segundo e não deve
    // reler todos os cartões.
    Connections {
        target: App.inputs
        enabled: root.visible
        function onDataChanged(topLeft, bottomRight, roles) {
            if (roles.length === 0 || roles.indexOf(InputModel.FrameRole) >= 0)
                root.refreshFrame()
        }
        function onModelReset() { root.refreshFrame() }
    }

    // Por cima de outro quadro (overlay no program): sem fundo onde o input é transparente.
    property bool layered: false

    readonly property bool hasSlide: !!input && input.slideTitle !== undefined && input.slideTitle.length > 0
    // Lower third: só a faixa embaixo; o resto do quadro é transparente, como na libobs.
    readonly property bool lowerThird: hasSlide && input.slideLayout === "lowerThird"

    color: lowerThird ? (layered ? "transparent" : Theme.video)
                      : hasSlide ? Theme.videoPlaceholderSlide : Theme.videoPlaceholder
    clip: true

    // Faixa do lower third: as mesmas frações de SlideLayouts::LowerThirdBand (5% de margem).
    Rectangle {
        visible: root.lowerThird
        x: root.width * 0.05
        y: root.height * 0.79
        width: root.width * 0.50
        height: root.height * 0.16
        color: Theme.videoAccent

        Column {
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.leftMargin: root.width * 0.02
            anchors.rightMargin: root.width * 0.02
            anchors.verticalCenter: parent.verticalCenter

            Text {
                width: parent.width
                text: root.lowerThird ? root.input.slideTitle : ""
                color: Theme.videoText
                font.family: Theme.sans
                font.pixelSize: Math.round(Math.max(6, root.height * 0.05))
                font.weight: Font.Bold
                elide: Text.ElideRight
            }
            Text {
                width: parent.width
                visible: text.length > 0
                text: root.lowerThird ? root.input.slideText : ""
                color: Theme.videoText
                font.family: Theme.sans
                font.pixelSize: Math.round(Math.max(5, root.height * 0.034))
                font.weight: Font.DemiBold
                elide: Text.ElideRight
                maximumLineCount: 1
            }
        }
    }

    // Texto (título em tela cheia)
    Column {
        visible: root.hasSlide && !root.lowerThird
        anchors.centerIn: parent
        width: parent.width * 0.9
        spacing: root.compact ? 2 : root.height * 0.025

        Text {
            width: parent.width
            text: root.hasSlide ? root.input.slideTitle : ""
            color: Theme.videoTextSecondary
            font.family: Theme.sans
            font.pixelSize: Math.round(Math.max(7, root.height * 0.04))
            font.weight: Font.DemiBold
            font.letterSpacing: 1
            horizontalAlignment: Text.AlignHCenter
            elide: Text.ElideRight
        }

        Text {
            width: parent.width
            text: root.hasSlide ? root.input.slideText : ""
            color: Theme.videoText
            font.family: Theme.sans
            font.pixelSize: Math.round(Math.max(8, root.height * 0.075))
            font.weight: Font.DemiBold
            horizontalAlignment: Text.AlignHCenter
            wrapMode: Text.WordWrap
            maximumLineCount: root.compact ? 1 : 4
            elide: Text.ElideRight
        }
    }

    // Câmera, vídeo, imagem: ícone genérico + nome
    Column {
        visible: !!root.input && !root.hasSlide
        anchors.centerIn: parent
        spacing: Math.max(4, root.height * 0.03)

        Rectangle {
            anchors.horizontalCenter: parent.horizontalCenter
            width: Math.max(18, root.height * 0.13)
            height: width * 0.68
            radius: 3
            color: "transparent"
            border.color: Theme.videoPlaceholderLine
            border.width: 1.5

            Rectangle {
                anchors.centerIn: parent
                width: parent.height * 0.42
                height: width
                radius: width / 2
                color: "transparent"
                border.color: Theme.videoPlaceholderLine
                border.width: 1.5
            }
        }

        Text {
            visible: !root.compact
            anchors.horizontalCenter: parent.horizontalCenter
            text: root.input ? root.input.name : ""
            color: Theme.videoTextSecondary
            font.family: Theme.sans
            font.pixelSize: Math.round(Math.max(10, root.height * 0.045))
        }
    }

    // Input de plugin: o quadro que o plugin desenhou (no motor simulado é a única imagem). Inteiro
    // e na proporção dele, como o motor encaixa o canvas nos monitores: esticado, o Hinário saía
    // deformado em caixa que não é 16:9 (monitor espremido numa tela baixa, cartão da Programação).
    Image {
        anchors.fill: parent
        visible: source.toString().length > 0
        source: root.frame
        fillMode: Image.PreserveAspectFit
        asynchronous: true
        cache: false
        smooth: true
    }

    Text {
        visible: root.input === null
        anchors.centerIn: parent
        text: qsTr("Sem input")
        color: Theme.videoTextTertiary
        font.family: Theme.sans
        font.pixelSize: 12
    }
}

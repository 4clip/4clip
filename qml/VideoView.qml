import QtQuick

// Quadro de vídeo de um input. Etapa 1: placeholder com o conteúdo simulado.
// Etapa 2: troca pelo item que desenha a fonte da libobs (obs_display).
Rectangle {
    id: root

    property int inputId: -1
    property bool compact: false
    readonly property var input: inputId >= 0 ? App.inputs.get(inputId) : null
    readonly property bool hasSlide: !!input && input.slideTitle !== undefined && input.slideTitle.length > 0

    color: hasSlide ? "#0F1A2E" : "#15171C"
    clip: true

    // Texto (hinário, bíblia)
    Column {
        visible: root.hasSlide
        anchors.centerIn: parent
        width: parent.width * 0.9
        spacing: root.compact ? 2 : root.height * 0.025

        Text {
            width: parent.width
            text: root.hasSlide ? root.input.slideTitle : ""
            color: Theme.textSecondary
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
            color: "#FFFFFF"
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
            border.color: "#8A909B"
            border.width: 1.5

            Rectangle {
                anchors.centerIn: parent
                width: parent.height * 0.42
                height: width
                radius: width / 2
                color: "transparent"
                border.color: "#8A909B"
                border.width: 1.5
            }
        }

        Text {
            visible: !root.compact
            anchors.horizontalCenter: parent.horizontalCenter
            text: root.input ? root.input.name : ""
            color: Theme.textSecondary
            font.family: Theme.sans
            font.pixelSize: Math.round(Math.max(10, root.height * 0.045))
        }
    }

    Text {
        visible: root.input === null
        anchors.centerIn: parent
        text: qsTr("Sem input")
        color: Theme.textTertiary
        font.family: Theme.sans
        font.pixelSize: 12
    }
}

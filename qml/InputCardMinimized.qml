import QtQuick

// Cartão minimizado (botão direito, como no vMix): coluna estreita com a altura dos outros, o
// número no alto, o nome na vertical e o ponto do program ou do preview embaixo. Com o mouse em
// cima, a grade mostra o InputCardPeek ao lado (miniatura, detalhe e a engrenagem).
Item {
    id: root

    required property int number
    required property string name
    property bool isProgram: false
    property bool isPreview: false
    property bool selected: false
    readonly property bool hovered: hover.hovered

    HoverHandler { id: hover }

    Rectangle {
        id: numberBadge
        anchors.horizontalCenter: parent.horizontalCenter
        anchors.top: parent.top
        anchors.topMargin: 6
        width: 22
        height: 20
        radius: 4
        color: root.selected ? Theme.primary : Theme.videoOverlay
        Text {
            anchors.centerIn: parent
            text: root.number
            color: root.selected ? Theme.textOnStrong : Theme.videoLabel
            font.family: Theme.mono
            font.pixelSize: 11
            font.weight: Font.DemiBold
        }
    }

    // O nome lido de baixo para cima, no espaço entre o número e o ponto.
    Item {
        id: nameArea
        anchors.top: numberBadge.bottom
        anchors.bottom: dot.top
        anchors.topMargin: 8
        anchors.bottomMargin: 8
        anchors.horizontalCenter: parent.horizontalCenter
        width: nameText.height

        Text {
            id: nameText
            anchors.centerIn: parent
            width: nameArea.height
            rotation: -90
            text: root.name
            color: Theme.text
            font.family: Theme.sans
            font.pixelSize: 12
            font.weight: Font.DemiBold
            horizontalAlignment: Text.AlignHCenter
            elide: Text.ElideRight
        }
    }

    Rectangle {
        id: dot
        anchors.horizontalCenter: parent.horizontalCenter
        anchors.bottom: parent.bottom
        anchors.bottomMargin: 10
        width: 8
        height: 8
        radius: 4
        visible: root.isProgram || root.isPreview
        color: root.isProgram ? Theme.program : Theme.preview
    }
}

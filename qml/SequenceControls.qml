pragma ComponentBehavior: Bound

import QtQuick

// Por cima da miniatura de uma Lista ou Slides: posição ("3/12") e, ao passar o mouse, setas ‹ ›
// e Reiniciar (volta ao primeiro), para andar sem abrir nada. A regra fica em App.media.
Item {
    id: controls

    property int inputId: -1
    property int index: -1
    property int count: 0
    // Distância da posição ("2/5") até a base: sobe acima da barra de mídia do cartão.
    property int positionBottomMargin: 6
    readonly property bool hovered: hover.hovered

    visible: count > 0

    HoverHandler { id: hover }

    component Arrow: Rectangle {
        id: arrow

        property string glyph
        property int delta
        property string accessibleName

        width: 28
        height: 28
        radius: 14
        color: arrowArea.pressed ? Theme.videoOverlayPressed : Theme.videoOverlay
        border.color: Theme.videoOverlayBorder
        visible: controls.hovered
        anchors.verticalCenter: parent.verticalCenter
        Accessible.role: Accessible.Button
        Accessible.name: accessibleName

        Text {
            anchors.centerIn: parent
            text: arrow.glyph
            color: Theme.videoText
            font.family: Theme.sans
            font.pixelSize: 16
            font.weight: Font.Bold
        }

        // MouseArea aceita o clique: a miniatura por baixo não manda o input para o preview.
        MouseArea {
            id: arrowArea
            anchors.fill: parent
            cursorShape: Qt.PointingHandCursor
            onClicked: arrow.delta > 0 ? App.inputLibrary.next(controls.inputId) : App.inputLibrary.previous(controls.inputId)
        }
    }

    Arrow {
        anchors.left: restart.right
        anchors.leftMargin: 6
        glyph: "‹"
        delta: -1
        accessibleName: qsTr("Item anterior")
    }

    Arrow {
        anchors.right: parent.right
        anchors.rightMargin: 6
        glyph: "›"
        delta: +1
        accessibleName: qsTr("Próximo item")
    }

    // Reiniciar antes do ‹, como no cartão do Hinário: o desenho tem 28 px, mas o clique pega
    // 36 px em volta. Já no primeiro fica apagado e o clique não faz nada (não cai na miniatura).
    Rectangle {
        id: restart

        readonly property bool available: controls.index > 0
        readonly property string glyph: "⏮\uFE0E" // símbolo, sem tradução

        anchors.left: parent.left
        anchors.leftMargin: 6
        anchors.verticalCenter: parent.verticalCenter
        width: 28
        height: 28
        radius: 14
        visible: controls.hovered
        opacity: available ? 1.0 : 0.4
        color: restartArea.pressed ? Theme.videoOverlayPressed : Theme.videoOverlay
        border.color: Theme.videoOverlayBorder
        Accessible.role: Accessible.Button
        Accessible.name: qsTr("Reiniciar (primeiro item)")

        Text {
            anchors.centerIn: parent
            text: restart.glyph
            color: Theme.videoText
            font.family: Theme.sans
            font.pixelSize: 12
        }

        MouseArea {
            id: restartArea
            anchors.centerIn: parent
            width: 36
            height: 36
            cursorShape: Qt.PointingHandCursor
            onClicked: if (restart.available) App.media.first(controls.inputId)
        }
    }

    Rectangle {
        anchors.left: parent.left
        anchors.bottom: parent.bottom
        anchors.margins: 6
        anchors.bottomMargin: controls.positionBottomMargin
        width: position.implicitWidth + 10
        height: 18
        radius: 4
        color: Theme.videoOverlay

        Text {
            id: position
            anchors.centerIn: parent
            text: qsTr("%1/%2").arg(controls.index + 1).arg(controls.count)
            color: Theme.videoLabel
            font.family: Theme.mono
            font.pixelSize: 10
            font.weight: Font.DemiBold
        }
    }
}

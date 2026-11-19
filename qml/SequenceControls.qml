pragma ComponentBehavior: Bound

import QtQuick

// Por cima da miniatura de uma Lista ou Slides: posição ("3/12") e setas ‹ › que
// aparecem ao passar o mouse, para avançar sem abrir nada.
Item {
    id: controls

    property int inputId: -1
    property int index: -1
    property int count: 0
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
        anchors.left: parent.left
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

    Rectangle {
        anchors.left: parent.left
        anchors.bottom: parent.bottom
        anchors.margins: 6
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

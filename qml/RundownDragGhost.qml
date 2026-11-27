import QtQuick
import QtQuick.Controls.Basic

// Etiqueta que segue o ponteiro durante o arraste na Programação (item ou bloco), por cima de
// tudo. É ela que as áreas de soltar dos itens recebem.
Rectangle {
    id: ghost

    property string label
    property bool active: false

    function follow(scenePoint: point) {
        x = scenePoint.x - width / 2
        y = scenePoint.y - height / 2
    }

    parent: Overlay.overlay
    visible: active
    width: ghostText.implicitWidth + 20
    height: 28
    radius: Theme.radiusControl
    color: Theme.selected
    border.color: Theme.accent
    Drag.active: visible
    Drag.keys: ["fourclip/rundown-item"]
    Drag.hotSpot.x: width / 2
    Drag.hotSpot.y: height / 2

    Text {
        id: ghostText
        anchors.centerIn: parent
        text: ghost.label
        color: Theme.text
        font.family: Theme.sans
        font.pixelSize: 12
        font.weight: Font.DemiBold
    }
}

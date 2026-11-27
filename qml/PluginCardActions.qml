pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

// Input de plugin: linha de estado ("Hino 15 · 2/6") e os botões que o plugin declarou
// (anterior, apresentar/parar, próxima, abrir janela; no Placar, +1 e o relógio), por cima da
// miniatura. Os botões aparecem ao passar o mouse, como as setas de Lista e Slides. Ícones
// aceitos: os de glyph() (lista em PluginTypes.h, Action::icon); outro vira "•".
Item {
    id: controls

    property int inputId: -1
    property string status: ""
    // Relido quando os plugins mudam (ativar, desativar, idioma).
    readonly property var info: App.plugins.plugins.length >= 0 ? App.plugins.inputInfo(inputId) : ({})
    readonly property var actions: info.cardActions || []

    HoverHandler { id: hover }

    function glyph(icon: string): string {
        switch (icon) {
        case "first": return "⏮\uFE0E"
        case "previous": return "‹"
        case "next": return "›"
        case "toggle": return "▶︎ ■"
        case "play": return "▶︎"
        case "stop": return "■"
        case "search": return qsTr("Buscar")
        case "plus": return "+1"
        case "open": return qsTr("Abrir")
        default: return "•"
        }
    }

    // Estado sempre visível, no canto de baixo (como "3/12" nas listas).
    Rectangle {
        anchors.right: parent.right
        anchors.bottom: parent.bottom
        anchors.margins: 6
        visible: controls.status.length > 0 || !controls.info.active
        // Nunca passa da largura do cartão: texto longo (o placar) é cortado no fim.
        width: Math.min(statusText.implicitWidth + 12, controls.width - 12)
        implicitHeight: 20
        radius: 4
        color: Theme.videoOverlay

        Text {
            id: statusText
            anchors.centerIn: parent
            width: Math.min(implicitWidth, parent.width - 12)
            elide: Text.ElideRight
            text: controls.info.active ? controls.status : qsTr("Plugin desativado")
            color: Theme.videoText
            font.family: Theme.sans
            font.pixelSize: 11
            font.weight: Font.DemiBold
        }
    }

    RowLayout {
        anchors.left: parent.left
        anchors.verticalCenter: parent.verticalCenter
        anchors.leftMargin: 6
        visible: hover.hovered && controls.actions.length > 0
        spacing: 4

        Repeater {
            model: controls.actions

            Rectangle {
                id: action
                required property var modelData

                implicitWidth: Math.max(28, label.implicitWidth + 14)
                implicitHeight: 28
                radius: 14
                color: area.pressed ? Theme.videoOverlayPressed : Theme.videoOverlay
                border.color: Theme.videoOverlayBorder
                Accessible.role: Accessible.Button
                Accessible.name: action.modelData.label

                Text {
                    id: label
                    anchors.centerIn: parent
                    text: controls.glyph(action.modelData.icon)
                    color: Theme.videoText
                    font.family: Theme.sans
                    // Palavras ("Buscar", "Abrir") em letra menor que os símbolos.
                    font.pixelSize: action.modelData.icon === "search" || action.modelData.icon === "open"
                                    || action.modelData.icon === "first" ? 11 : 15
                    font.weight: Font.Bold
                }

                // Aceita o clique: a miniatura por baixo não manda o input para o preview.
                MouseArea {
                    id: area
                    anchors.fill: parent
                    cursorShape: Qt.PointingHandCursor
                    hoverEnabled: true
                    ToolTip.visible: containsMouse
                    ToolTip.delay: 500
                    ToolTip.text: action.modelData.label
                    onClicked: App.plugins.run(action.modelData.id, controls.inputId)
                }
            }
        }
    }
}

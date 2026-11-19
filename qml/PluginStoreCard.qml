pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Layouts

// Um plugin da loja com cara de input do switcher: quadro 16:9 com o ícone e tally na borda
// (verde instalado, âmbar atualização, vermelho recolhido). Clicar abre a página do plugin.
Rectangle {
    id: card

    required property var modelData
    signal opened(string pluginId)

    readonly property string pluginState: modelData.state
    readonly property color tally: pluginState === "installed" ? Theme.preview
                                 : pluginState === "update" || pluginState === "pending" ? Theme.warning
                                 : pluginState === "recalled" ? Theme.program
                                 : Theme.cardBorder

    implicitHeight: content.implicitHeight + 20
    radius: Theme.radiusCard
    color: Theme.card
    // Incompatível não esmaece o cartão (o texto perderia contraste): o selo já diz.
    border.color: activeFocus ? Theme.accentText
                : hover.hovered && pluginState === "available" ? Theme.preview : tally
    border.width: pluginState === "available" && !hover.hovered && !activeFocus ? 1 : 2
    activeFocusOnTab: true

    HoverHandler { id: hover }
    TapHandler { onTapped: card.opened(card.modelData.id) }
    Keys.onReturnPressed: card.opened(card.modelData.id)
    Keys.onEnterPressed: card.opened(card.modelData.id)
    Keys.onSpacePressed: card.opened(card.modelData.id)
    Accessible.role: Accessible.Button
    Accessible.name: qsTr("Abrir %1 na loja").arg(card.modelData.name)
    Accessible.focusable: true
    Accessible.onPressAction: card.opened(card.modelData.id)

    ColumnLayout {
        id: content
        x: 10
        y: 10
        width: parent.width - 20
        spacing: 6

        Rectangle {
            Layout.fillWidth: true
            Layout.preferredHeight: width * 9 / 16
            radius: Theme.radiusControl
            color: Theme.frame

            Image {
                anchors.centerIn: parent
                width: parent.height * 0.4
                height: width
                source: card.modelData.icon
                sourceSize: Qt.size(width, height)
                fillMode: Image.PreserveAspectFit
            }
            PluginStoreBadge {
                anchors.right: parent.right
                anchors.top: parent.top
                anchors.margins: 6
                pluginState: card.pluginState
            }
        }
        Text {
            Layout.fillWidth: true
            text: card.modelData.name
            color: Theme.text
            font.family: Theme.sans
            font.pixelSize: 14
            font.weight: Font.DemiBold
            elide: Text.ElideRight
        }
        Text {
            Layout.fillWidth: true
            text: card.modelData.summary
            color: Theme.textSecondary
            font.family: Theme.sans
            font.pixelSize: 12
            wrapMode: Text.WordWrap
            maximumLineCount: 2
            elide: Text.ElideRight
        }
        Text {
            Layout.fillWidth: true
            text: qsTr("%1 · v%2 · %3").arg(card.modelData.category).arg(card.modelData.version).arg(card.modelData.publisher)
            color: Theme.textTertiary
            font.family: Theme.mono
            font.pixelSize: 11
            elide: Text.ElideRight
        }
    }
}

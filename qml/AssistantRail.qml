import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

// Trilho fino na lateral direita da tela principal com o botão do assistente (design/mockup/
// Assistant.dc.html). Só aparece com o assistente ligado em Configurações › Assistente.
// O selo vermelho avisa que um cartão espera o operador com o chat fechado.
Rectangle {
    id: rail

    property bool chatOpen: false
    signal toggled

    implicitWidth: 52
    radius: Theme.radiusCard
    color: Theme.panel
    border.color: Theme.panelBorder

    ColumnLayout {
        anchors.top: parent.top
        anchors.horizontalCenter: parent.horizontalCenter
        anchors.topMargin: 10
        spacing: 8

        TButton {
            id: assistantButton
            implicitWidth: 38
            implicitHeight: 38
            leftPadding: 0
            rightPadding: 0
            checkable: false
            fill: rail.chatOpen ? Theme.selected : Theme.button
            stroke: rail.chatOpen ? Theme.accent : Theme.fieldBorder
            Accessible.name: rail.chatOpen ? qsTr("Fechar o assistente") : qsTr("Abrir o assistente")
            ToolTip.visible: hovered
            ToolTip.delay: 600
            ToolTip.text: qsTr("Assistente")
            onClicked: rail.toggled()

            contentItem: Item {
                AssistantIcon {
                    anchors.centerIn: parent
                    size: 18
                    color: rail.chatOpen ? Theme.accentText : Theme.textButton
                }
            }

            Rectangle {
                visible: !rail.chatOpen && App.assistant.waitingOperator
                anchors.top: parent.top
                anchors.right: parent.right
                anchors.margins: -6
                width: 18
                height: 18
                radius: 9
                color: Theme.programLabel
                border.width: 2
                border.color: Theme.panel

                Text {
                    anchors.centerIn: parent
                    text: "1"
                    color: Theme.textOnPrimary
                    font.family: Theme.sans
                    font.pixelSize: 11
                    font.weight: Font.Bold
                }
            }
        }
    }
}

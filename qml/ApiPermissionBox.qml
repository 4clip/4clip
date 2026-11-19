import QtQuick
import QtQuick.Controls.Basic

// Caixa de uma permissão na tabela "Permissões por token" (mockup ApiWebsocket): 22 px
// desenhados num alvo de 36 px. Não guarda estado: `on` vem do modelo e o clique só avisa
// (`changeRequested`), quem usa chama o App.api.tokens.
AbstractButton {
    id: box

    property bool on: false
    signal changeRequested(bool on)

    implicitWidth: 36
    implicitHeight: 36
    focusPolicy: Qt.TabFocus
    hoverEnabled: true
    opacity: enabled ? 1.0 : 0.55
    Accessible.role: Accessible.CheckBox
    Accessible.checkable: true
    Accessible.checked: on

    onClicked: changeRequested(!on)

    contentItem: Item {}

    background: Item {
        Rectangle {
            anchors.centerIn: parent
            width: 22
            height: 22
            radius: 5
            color: box.on ? Theme.primary : Theme.field
            border.width: box.visualFocus ? 2 : 1.5
            border.color: box.visualFocus ? Theme.accentText : (box.on ? Theme.accent : Theme.neutralDot)

            Text {
                anchors.centerIn: parent
                visible: box.on
                text: "✓"
                color: Theme.textOnPrimary
                font.pixelSize: 13
                font.weight: Font.Bold
            }
        }
    }
}

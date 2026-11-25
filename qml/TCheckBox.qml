import QtQuick
import QtQuick.Controls.Basic

// Caixa de marcar do 4clip: `boxSize` desenhado (22 px na tabela "Permissões por token", 16 px
// no rodapé das boas-vindas) num alvo de 36 px. Não guarda estado: `on` vem de quem usa e o
// clique só avisa (`changeRequested`); quem usa grava no controlador.
AbstractButton {
    id: box

    property bool on: false
    property int boxSize: 22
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
            width: box.boxSize
            height: box.boxSize
            radius: Math.round(box.boxSize * 0.23)
            color: box.on ? Theme.primary : Theme.field
            border.width: box.visualFocus ? 2 : 1.5
            border.color: box.visualFocus ? Theme.accentText : (box.on ? Theme.accent : Theme.neutralDot)

            Text {
                anchors.centerIn: parent
                visible: box.on
                text: "✓"
                color: Theme.textOnPrimary
                font.pixelSize: Math.round(box.boxSize * 0.6)
                font.weight: Font.Bold
            }
        }
    }
}

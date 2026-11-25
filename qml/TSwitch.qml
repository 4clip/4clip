import QtQuick
import QtQuick.Controls.Basic

// Interruptor do 4clip (trilho 40×24, bolinha branca), igual ao do mockup.
// Dê um Accessible.name: o interruptor sozinho não diz o que liga.
// A área de clique tem 36 px de altura (alvo mínimo), maior que o trilho de 24.
// Desligado (enabled: false) ele não se apaga sozinho: quem o usa apaga a linha ou o cartão
// inteiro (opacity), para a opacidade não se multiplicar.
Switch {
    id: toggle

    padding: 0
    spacing: 0
    implicitWidth: 40
    implicitHeight: 36

    indicator: Rectangle {
        x: 0
        y: (toggle.height - height) / 2
        implicitWidth: 40
        implicitHeight: 24
        radius: 12
        color: toggle.checked ? Theme.accent : Theme.switchOff
        border.color: toggle.visualFocus ? Theme.accentText : "transparent"
        border.width: 2

        Rectangle {
            width: 18
            height: 18
            radius: 9
            y: 3
            x: toggle.checked ? parent.width - width - 3 : 3
            color: Theme.switchKnob
            Behavior on x { NumberAnimation { duration: 120 } }
        }
    }
    contentItem: Item {}
}

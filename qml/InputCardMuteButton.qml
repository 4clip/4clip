import QtQuick
import QtQuick.Controls.Basic

// O ♪ do cartão: mudo do input (o mesmo M da faixa no mixer). Com o som no ar, um ponto
// vermelho no canto; mudo, "×". O estado vem do App.inputSound (o QML não deduz).
TButton {
    id: button

    required property int inputId
    required property string name
    required property bool muted

    readonly property int soundState: App.inputSound.revision >= 0 ? App.inputSound.stateOf(inputId) : InputSound.Silent

    function describe() {
        switch (soundState) {
        case InputSound.OnAir: return qsTr("O som está no ar")
        case InputSound.Held: return qsTr("Tocando fora do ar")
        case InputSound.Muted: return qsTr("Mudo")
        }
        return qsTr("Sem som agora")
    }

    function tip() {
        switch (soundState) {
        case InputSound.OnAir: return qsTr("Som de %1: no ar").arg(name)
        case InputSound.Held: return qsTr("Som de %1: tocando, mas não sai. Entra quando %1 for ao ar.").arg(name)
        case InputSound.Muted: return qsTr("%1 está mudo").arg(name)
        }
        return qsTr("Som de %1: parado").arg(name)
    }

    implicitWidth: 22
    implicitHeight: 20
    leftPadding: 0
    rightPadding: 0
    textSize: 10
    text: muted ? "×" : "♪"
    fill: muted ? Theme.dangerBg : Theme.button
    stroke: muted ? Theme.dangerBorder : Theme.fieldBorder
    ink: muted ? Theme.dangerText : Theme.textButton
    Accessible.name: (muted ? qsTr("Tirar mudo de %1") : qsTr("Mutar %1")).arg(name)
    Accessible.description: describe()
    ToolTip.visible: hovered
    ToolTip.delay: 600
    ToolTip.text: tip()
    onClicked: App.inputLibrary.toggleMute(inputId)

    Rectangle {
        visible: button.soundState === InputSound.OnAir
        anchors.right: parent.right
        anchors.top: parent.top
        anchors.margins: 2
        width: 5
        height: 5
        radius: 2.5
        color: Theme.programLabel
    }
}

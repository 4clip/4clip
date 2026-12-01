import QtQuick

// Medidor L/R na borda direita da miniatura do cartão (inputs com som). No ar: cheio; tocando
// fora do ar: cinza que mexe; mudo: some; parado: trilho vazio (o cartão não muda de forma).
Item {
    id: meter

    required property int inputId

    readonly property int soundState: App.inputSound.revision >= 0 ? App.inputSound.stateOf(inputId) : InputSound.Silent
    readonly property bool held: soundState === InputSound.Held
    // Invisível (mudo ou input sem som) ou parado sem sinal: fica fora do aviso de 20 Hz dos níveis.
    readonly property bool active: visible && soundState !== InputSound.Silent

    implicitWidth: 7
    visible: soundState !== InputSound.Muted
    Accessible.ignored: true

    Rectangle {
        anchors.fill: parent
        anchors.margins: -1
        radius: 2
        color: Theme.videoShade
        opacity: 0.6
    }
    Row {
        anchors.fill: parent
        spacing: 1
        AudioMeter {
            width: 3
            height: parent.height
            levelDb: meter.active && App.inputSound.levelsRevision >= 0 ? App.inputSound.levelLeftOf(meter.inputId) : -60
            dimmed: meter.held
        }
        AudioMeter {
            width: 3
            height: parent.height
            levelDb: meter.active && App.inputSound.levelsRevision >= 0 ? App.inputSound.levelRightOf(meter.inputId) : -60
            dimmed: meter.held
        }
    }
}

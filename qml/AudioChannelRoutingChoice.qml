pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Layouts

// "PARA ONDE VAI" do popover do canal: os mesmos botões do ChannelBusesMenu (M e os buses
// ativos). Sem o M, o aviso de que o canal não vai para a transmissão nem para a gravação.
ColumnLayout {
    id: routing

    property int mixes: 1
    signal toggled(string letter, int mix)

    // M e os buses ativos: [{letter, mix}].
    readonly property var choices: [{ letter: "M", mix: 0 }].concat(App.audioSettings.activeBuses)
    readonly property bool masterOff: (mixes & 1) === 0

    spacing: 6

    RowLayout {
        spacing: 6
        Text {
            text: qsTr("PARA ONDE VAI")
            color: Theme.textSecondary
            font.family: Theme.sans
            font.pixelSize: 11
            font.weight: Font.Bold
            font.letterSpacing: 1.2
        }
        InfoTip {
            text: qsTr("M é o que vai para a transmissão e a gravação. A a E são mixagens separadas, como o retorno.")
        }
    }
    Row {
        spacing: 6

        Repeater {
            model: routing.choices

            TButton {
                required property var modelData
                readonly property bool routed: (routing.mixes & (1 << modelData.mix)) !== 0
                readonly property bool isMasterMix: modelData.mix === 0

                width: 40
                implicitHeight: 36
                leftPadding: 0
                rightPadding: 0
                textSize: 12
                text: modelData.letter
                fill: !routed ? Theme.button : (isMasterMix ? Theme.previewLabel : Theme.selected)
                stroke: !routed ? Theme.fieldBorder : (isMasterMix ? Theme.preview : Theme.accent)
                ink: !routed ? Theme.textTertiary : (isMasterMix ? Theme.textOnStrong : Theme.text)
                Accessible.name: isMasterMix ? qsTr("Enviar para o Master") : qsTr("Enviar para o bus %1").arg(modelData.letter)
                Accessible.checkable: true
                Accessible.checked: routed
                onClicked: routing.toggled(modelData.letter, modelData.mix)
            }
        }
    }
    Text {
        visible: routing.choices.length === 1
        text: qsTr("Ligue buses em Configurações › Áudio.")
        color: Theme.textTertiary
        font.family: Theme.sans
        font.pixelSize: 11
    }
    WarningNote {
        Layout.fillWidth: true
        visible: routing.masterOff
        text: qsTr("Fora do Master: este canal não vai para a transmissão nem para a gravação.")
    }
}

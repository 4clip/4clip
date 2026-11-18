pragma ComponentBehavior: Bound

import QtQuick

// Envio de um canal do mixer ao Master e aos buses ativos, embaixo do mudo. Na faixa de 64 px
// não cabem alvos de 36 px para cada mixagem: um botão só mostra as letras (acesas as que
// recebem o canal, como os marcadores do mockup) e abre o ChannelBusesMenu com os botões.
// A faixa do Master não tem envio (ela é a soma), mas reserva a mesma altura para alinhar.
Item {
    id: root

    required property int row
    required property string channelName
    required property int mixes
    required property bool isMaster

    // M e os buses ativos: [{letter, mix}].
    readonly property var choices: [{ letter: "M", mix: 0 }].concat(App.audioSettings.activeBuses)
    readonly property var routedLetters: choices.filter(choice => (mixes & (1 << choice.mix)) !== 0)
                                                .map(choice => choice.letter)

    implicitHeight: 36

    TButton {
        id: button
        anchors.fill: parent
        visible: !root.isMaster
        leftPadding: 2
        rightPadding: 2
        Accessible.name: qsTr("Envio de %1 aos buses").arg(root.channelName)
        Accessible.description: root.routedLetters.length > 0
                                ? qsTr("Vai para: %1").arg(root.routedLetters.join(", "))
                                : qsTr("Não vai para nenhuma mixagem")
        onClicked: menu.open()

        contentItem: Row {
            spacing: 2

            Repeater {
                model: root.choices

                Text {
                    required property var modelData
                    readonly property bool routed: (root.mixes & (1 << modelData.mix)) !== 0
                    readonly property bool masterOff: modelData.mix === 0 && !routed

                    width: (button.availableWidth - 2 * (root.choices.length - 1)) / root.choices.length
                    height: button.availableHeight
                    text: modelData.letter
                    color: masterOff ? Theme.warning : (routed ? Theme.accentTextStrong : Theme.textTertiary)
                    opacity: routed || masterOff ? 1 : 0.5
                    font.family: Theme.sans
                    font.pixelSize: 10
                    font.weight: routed ? Font.Bold : Font.Normal
                    font.strikeout: masterOff
                    horizontalAlignment: Text.AlignHCenter
                    verticalAlignment: Text.AlignVCenter
                }
            }
        }
    }

    ChannelBusesMenu {
        id: menu
        // A faixa fica no pé do mixer: o menu abre para cima.
        x: Math.round((root.width - width) / 2)
        y: -height - 4
        row: root.row
        channelName: root.channelName
        mixes: root.mixes
        choices: root.choices
    }
}

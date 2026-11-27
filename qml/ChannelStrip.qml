pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Layouts

// Canal do mixer: nome (abre o popover do canal) e de onde vem o som, volume em dB, medidores
// L/R, fader, mudo e envio aos buses ativos. Aparelho desconectado ou não encontrado: borda
// âmbar, medidores apagados e "—" no lugar do volume. Botão direito: editar, renomear, remover.
Rectangle {
    id: strip

    required property int index
    required property string name
    required property real volumeDb
    required property real levelLeft
    required property real levelRight
    required property bool muted
    required property int mixes
    required property bool isMaster
    required property string device
    required property string deviceName
    required property int deviceInputs
    required property bool deviceBuiltIn
    required property int sourceState

    readonly property bool missing: sourceState === AudioModel.SourceDisconnected
                                    || sourceState === AudioModel.SourceNotFound
    readonly property bool dimmed: muted || (!isMaster && sourceState !== AudioModel.SourceReady)
    property bool flashing: false

    // "edit", "rename" ou "remove": quem tem o popover (AudioMixer) abre no modo pedido.
    signal editRequested(string mode)

    // Canal novo: a borda pisca em accent por 1,2 s.
    function flash() {
        flashing = true
        flashTimer.restart()
    }

    readonly property real minDb: -60
    readonly property real maxDb: 10

    implicitWidth: 64
    radius: 6
    color: Theme.card
    border.color: flashing ? Theme.accent : (missing ? Theme.warning : Theme.cardBorder)
    border.width: flashing ? 2 : 1

    Timer {
        id: flashTimer
        interval: 1200
        onTriggered: strip.flashing = false
    }

    TapHandler {
        enabled: !strip.isMaster
        acceptedButtons: Qt.RightButton
        onTapped: point => {
            menu.x = point.position.x
            menu.y = point.position.y
            menu.open()
        }
    }

    ChannelStripMenu {
        id: menu
        onChosen: mode => strip.editRequested(mode)
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 6
        spacing: 6

        ChannelStripHeader {
            Layout.fillWidth: true
            name: strip.name
            isMaster: strip.isMaster
            device: strip.device
            deviceName: strip.deviceName
            deviceInputs: strip.deviceInputs
            deviceBuiltIn: strip.deviceBuiltIn
            sourceState: strip.sourceState
            onEditRequested: strip.editRequested("edit")
        }

        Text {
            Layout.fillWidth: true
            text: strip.missing ? "—" : strip.volumeDb.toFixed(1).replace(".", ",")
            color: Theme.textSecondary
            font.family: Theme.mono
            font.pixelSize: 11
            horizontalAlignment: Text.AlignHCenter
        }

        RowLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            spacing: 3

            Item { Layout.fillWidth: true }
            AudioMeter { Layout.fillHeight: true; levelDb: strip.levelLeft; dimmed: strip.dimmed }
            AudioMeter { Layout.fillHeight: true; levelDb: strip.levelRight; dimmed: strip.dimmed }
            TFader {
                Layout.fillHeight: true
                from: strip.minDb
                to: strip.maxDb
                value: strip.volumeDb
                Accessible.name: qsTr("Volume de %1").arg(strip.name)
                onMoved: App.audio.setVolume(strip.index, value)
            }
            Item { Layout.fillWidth: true }
        }

        TButton {
            Layout.fillWidth: true
            implicitHeight: 26
            leftPadding: 0
            rightPadding: 0
            textSize: 11
            text: qsTr("M")
            fill: strip.muted ? Theme.dangerBg : Theme.button
            stroke: strip.muted ? Theme.program : Theme.fieldBorder
            ink: strip.muted ? Theme.dangerText : Theme.textButton
            Accessible.name: (strip.muted ? qsTr("Tirar mudo de %1") : qsTr("Mutar %1")).arg(strip.name)
            onClicked: App.audio.toggleMute(strip.index)
        }

        // O Master não envia (ele é a soma): no lugar do envio, o "Aqui" do som neste computador.
        ComputerOutputButton {
            Layout.fillWidth: true
            visible: strip.isMaster
        }
        ChannelBuses {
            Layout.fillWidth: true
            visible: !strip.isMaster
            row: strip.index
            channelName: strip.name
            mixes: strip.mixes
            isMaster: strip.isMaster
        }
    }
}

pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

// Faixa de um input com som no mixer (vídeo, lista, câmera, NDI, stream, página): número e nome
// (abre "Som de %1"), quando o som sai, volume da faixa (separado do ganho), medidores, mudo
// (o mesmo ♪ do cartão) e envio. Moldura vermelha quando o som está no ar. O estado vem do C++
// (InputAudioState): a faixa só mostra.
Rectangle {
    id: strip

    required property int inputId
    required property int number
    required property string name
    required property int kind
    required property real volumeDb
    required property bool muted
    required property int audioMode
    required property int soundState
    required property real levelLeft
    required property real levelRight

    readonly property bool onAir: soundState === InputSound.OnAir
    readonly property bool alwaysOn: audioMode === 1 // InputAudio::Mode::AlwaysOn
    readonly property bool mutedCamera: muted && (kind === InputKind.Camera || kind === InputKind.Network)
    signal soundRequested
    signal propertiesRequested

    implicitWidth: 56
    radius: 6
    color: Theme.card
    border.color: onAir ? Theme.program : Theme.cardBorder
    border.width: onAir ? 1.5 : 1

    TapHandler {
        acceptedButtons: Qt.RightButton
        onTapped: point => {
            menu.x = point.position.x
            menu.y = point.position.y
            menu.open()
        }
    }
    InputStripMenu {
        id: menu
        inputId: strip.inputId
        audioMode: strip.audioMode
        onPropertiesRequested: strip.propertiesRequested()
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 5
        spacing: 6

        InputStripHeader {
            Layout.fillWidth: true
            number: strip.number
            name: strip.name
            alwaysOn: strip.alwaysOn
            onClicked: strip.soundRequested()
        }
        Text {
            Layout.fillWidth: true
            text: strip.volumeDb.toFixed(1).replace(".", ",")
            color: Theme.textSecondary
            font.family: Theme.mono
            font.pixelSize: 11
            horizontalAlignment: Text.AlignHCenter
        }
        RowLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            spacing: 3
            // Câmera muda por padrão: o corpo esmaece, mas o fader continua valendo.
            opacity: strip.mutedCamera ? 0.4 : 1

            Item { Layout.fillWidth: true }
            AudioMeter { Layout.fillHeight: true; levelDb: strip.levelLeft; dimmed: !strip.onAir }
            AudioMeter { Layout.fillHeight: true; levelDb: strip.levelRight; dimmed: !strip.onAir }
            TFader {
                Layout.fillHeight: true
                from: App.audio.minDb
                to: App.audio.maxDb
                value: strip.volumeDb
                Accessible.name: qsTr("Volume de %1").arg(strip.name)
                onMoved: App.inputAudio.setVolume(strip.inputId, value)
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
            onClicked: App.inputLibrary.toggleMute(strip.inputId)
        }
        // Envio: o som dos inputs vai só ao Master. etapa 4: envio de inputs aos buses (hoje
        // ObsInputScenes só tem o Master).
        TButton {
            Layout.fillWidth: true
            implicitHeight: 20
            enabled: false
            leftPadding: 0
            rightPadding: 0
            textSize: 10
            text: qsTr("M")
            Accessible.name: qsTr("Envio de %1: só o Master").arg(strip.name)
        }
    }
}

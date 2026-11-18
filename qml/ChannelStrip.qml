pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Layouts

// Canal do mixer: nome, volume em dB, medidores L/R, fader, mudo e buses A/B.
Rectangle {
    id: strip

    required property int index
    required property string name
    required property real volumeDb
    required property real levelLeft
    required property real levelRight
    required property bool muted
    required property bool busA
    required property bool busB

    readonly property real minDb: -60
    readonly property real maxDb: 10

    implicitWidth: 64
    radius: 6
    color: Theme.card
    border.color: Theme.cardBorder

    // Medidor de -60 a 0 dBFS. A escala de cor ocupa a altura toda e o nível
    // só revela até onde chegou: amarelo acima do nível de referência (Configurações › Áudio,
    // padrão -18 dBFS), vermelho acima de -3.
    component Meter: Rectangle {
        id: meter

        property real levelDb: -60
        property bool dimmed: false
        readonly property real ratio: Math.max(0, Math.min(1, (levelDb + 60) / 60))
        // Amarelo acima do nível de referência (Configurações › Áudio), na escala de -60 a 0 dB.
        readonly property real referenceStop: Math.min(0.99, Math.max(0.06, -App.audioSettings.referenceDb / 60))

        implicitWidth: 5
        radius: 1
        color: Theme.field

        Item {
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.bottom: parent.bottom
            height: meter.height * meter.ratio
            clip: true
            opacity: meter.dimmed ? 0.35 : 1.0

            Rectangle {
                anchors.left: parent.left
                anchors.right: parent.right
                anchors.bottom: parent.bottom
                height: meter.height
                gradient: Gradient {
                    GradientStop { position: 0.0; color: Theme.program }
                    GradientStop { position: 0.05; color: Theme.program }
                    GradientStop { position: 0.051; color: Theme.warning }
                    GradientStop { position: meter.referenceStop; color: Theme.warning }
                    GradientStop { position: meter.referenceStop + 0.001; color: Theme.preview }
                    GradientStop { position: 1.0; color: Theme.preview }
                }
            }
        }
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 6
        spacing: 6

        Text {
            Layout.fillWidth: true
            text: strip.name
            color: Theme.text
            font.family: Theme.sans
            font.pixelSize: 11
            font.weight: Font.DemiBold
            horizontalAlignment: Text.AlignHCenter
            elide: Text.ElideRight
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

            Item { Layout.fillWidth: true }
            Meter { Layout.fillHeight: true; levelDb: strip.levelLeft; dimmed: strip.muted }
            Meter { Layout.fillHeight: true; levelDb: strip.levelRight; dimmed: strip.muted }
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

        RowLayout {
            Layout.fillWidth: true
            spacing: 4

            Repeater {
                model: ["A", "B"]

                delegate: TButton {
                    required property string modelData
                    readonly property bool active: modelData === "A" ? strip.busA : strip.busB

                    Layout.fillWidth: true
                    implicitHeight: 22
                    leftPadding: 0
                    rightPadding: 0
                    textSize: 10
                    text: modelData
                    fill: active ? Theme.selected : Theme.button
                    stroke: active ? Theme.accent : Theme.fieldBorder
                    ink: active ? Theme.accentTextStrong : Theme.textTertiary
                    Accessible.name: qsTr("Bus %1 de %2").arg(modelData).arg(strip.name)
                    onClicked: App.audio.toggleBus(strip.index, modelData)
                }
            }
        }
    }
}

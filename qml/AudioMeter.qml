import QtQuick

// Medidor de -60 a 0 dBFS (mixer e multiview). A escala de cor ocupa a altura toda e o nível
// só revela até onde chegou: amarelo acima do nível de referência (Configurações › Áudio,
// padrão -18 dBFS), vermelho acima de -3. Mudo esmaece, mas continua medindo.
Rectangle {
    id: meter

    property real levelDb: -60
    property bool dimmed: false
    // Fundo do trilho. Sobre o vídeo (multiview) o fundo fica escuro nos dois temas.
    property color trackColor: Theme.field
    readonly property real ratio: Math.max(0, Math.min(1, (levelDb + 60) / 60))
    // Amarelo acima do nível de referência (Configurações › Áudio), na escala de -60 a 0 dB.
    readonly property real referenceStop: Math.min(0.99, Math.max(0.06, -App.audioSettings.referenceDb / 60))

    implicitWidth: 5
    radius: 1
    color: meter.trackColor
    Accessible.ignored: true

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

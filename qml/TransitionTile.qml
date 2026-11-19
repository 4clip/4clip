import QtQuick

// Botão de uma transição configurada: nome em cima e, embaixo, a duração ("0,5 s"). Stinger mostra
// "auto" (a duração vem do vídeo) ou que falta o vídeo. Usado no painel e em Configurações › Transições.
TButton {
    id: tile

    // Um item de App.transitions.buttons (ou o describeOwn de um input).
    property var button: ({})
    property bool chosen: false

    readonly property bool isStinger: button.kind === "Stinger"
    readonly property bool lacksVideo: isStinger && (button.needsVideo === true || button.videoMissing === true)

    function seconds(ms) {
        return qsTr("%1 s").arg(Number(ms / 1000).toLocaleString(Qt.locale(), "f", 1))
    }

    implicitHeight: 40
    leftPadding: 4
    rightPadding: 4
    textSize: 12
    text: button.name || ""
    subtitle: button.kind === "Cut" ? qsTr("na hora")
            : button.videoMissing === true ? qsTr("vídeo sumiu")
            : button.needsVideo === true ? qsTr("sem vídeo")
            : isStinger ? qsTr("auto")
            : seconds(button.durationMs || 0)
    subInk: lacksVideo ? Theme.warningText : Theme.textSecondary
    fill: chosen ? Theme.selected : Theme.button
    stroke: chosen ? Theme.accent : Theme.fieldBorder
    Accessible.name: qsTr("%1, %2").arg(text).arg(subtitle)
}

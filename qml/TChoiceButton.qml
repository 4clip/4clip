import QtQuick

// Botão de escolha (quando, ação, canal): destacado quando escolhido.
TButton {
    property bool chosen: false

    implicitHeight: 36
    textSize: 12
    fill: chosen ? Theme.selected : Theme.button
    stroke: chosen ? Theme.accent : Theme.fieldBorder
    ink: chosen ? Theme.accentTextStrong : Theme.textButton
}

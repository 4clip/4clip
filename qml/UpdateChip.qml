import QtQuick

// Aviso discreto de versão nova na barra superior (design/mockup/Updates.dc.html, item 1). Nunca
// abre nada sozinho por cima da operação: só este botão, que abre o diálogo.
TButton {
    id: chip

    readonly property UpdateTexts texts: UpdateTexts {}

    visible: App.updates.announce
    implicitHeight: 30
    textSize: 12
    text: chip.texts.chip()
    fill: Theme.selected
    stroke: Theme.accent
    ink: Theme.selectedText
    Accessible.name: chip.text
}

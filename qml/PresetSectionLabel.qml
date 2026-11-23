import QtQuick

// Rótulo de seção da coluna "Começar" da tela de presets (caixa alta, discreto).
Text {
    property string label

    text: label.toUpperCase()
    color: Theme.textSecondary
    font.family: Theme.sans
    font.pixelSize: 11
    font.weight: Font.Bold
    font.letterSpacing: 1.2
}

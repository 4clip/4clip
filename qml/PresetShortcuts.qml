import QtQuick

// Atalhos fixos dos presets na janela principal. Cmd+S salva no arquivo do preset; sem arquivo
// ainda, abre "Salvar preset". No modo treino (tour) o preset de treino não é salvo (o C++
// recusa), então o Cmd+S nem abre o diálogo. Cmd+O abre a tela de presets.
Item {
    id: shortcuts

    required property PresetSaveDialog dialog
    required property PresetsHome presetsScreen

    Shortcut {
        sequences: [StandardKey.Save]
        enabled: !App.training.active
        onActivated: if (!App.presets.save()) shortcuts.dialog.openForCurrent()
    }
    Shortcut {
        sequences: [StandardKey.Open]
        onActivated: shortcuts.presetsScreen.open()
    }
}

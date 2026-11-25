import QtQuick

// Boas-vindas e tour do primeiro evento sobre a janela principal: o véu e o cartão do tour
// (os diálogos abrem por cima dele), o diálogo de boas-vindas e o que abre depois deles.
Item {
    id: onboardingLayer

    required property PresetsHome presetsScreen
    required property SettingsDialog settingsDialog

    // Ao abrir o 4clip (sem --open): as boas-vindas vêm antes da tela de presets.
    function showAtStartup() {
        connections.showAtStartup()
    }

    // --open=welcome[:1-5] e --open=tour[:1-9]; false para os outros --open.
    function openForCapture(argument) {
        return connections.openForCapture(argument)
    }

    TourOverlay {
        anchors.fill: parent
    }

    WelcomeDialog { id: welcome }

    OnboardingConnections {
        id: connections
        welcomeDialog: welcome
        presetsScreen: onboardingLayer.presetsScreen
        settingsDialog: onboardingLayer.settingsDialog
    }
}

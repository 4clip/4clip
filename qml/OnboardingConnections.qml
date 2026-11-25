import QtQuick

// Boas-vindas e tour do primeiro evento na janela principal: quando as boas-vindas aparecem
// (App.onboarding decide), o que abre depois delas e do tour, e os --open de captura. As
// regras ficam no C++; aqui só se abre e fecha o que cada sinal pede.
Item {
    id: onboarding

    required property WelcomeDialog welcomeDialog
    required property PresetsHome presetsScreen
    required property SettingsDialog settingsDialog

    visible: false

    // Ao abrir o 4clip (sem --open): as boas-vindas vêm antes da tela de presets.
    function showAtStartup() {
        if (App.onboarding.welcomeAtStartup())
            onboarding.welcomeDialog.openAtStartup()
        else if (App.presets.currentPath.length === 0)
            onboarding.presetsScreen.open()
    }

    // --open=welcome[:slide 1-5] e --open=tour[:passo 1-9] (capturas e conferência). Devolve
    // false para os outros --open.
    function openForCapture(argument) {
        const parts = argument.split(":")
        const index = parts.length > 1 ? parseInt(parts[1]) - 1 : 0
        if (parts[0] === "--open=welcome")
            onboarding.welcomeDialog.openAt(index)
        else if (parts[0] !== "--open=tour")
            return false
        else if (App.tour.start() && index > 0)
            App.tour.showStep(index)
        return true
    }

    // Diálogos que podem ter pedido o tour (Configurações, tela de presets) fecham quando ele
    // começa, e também quando ele é recusado: o aviso fica na janela principal, embaixo deles.
    function closeTourCallers() {
        onboarding.settingsDialog.close()
        onboarding.presetsScreen.close()
    }

    Connections {
        target: onboarding.welcomeDialog
        function onDismissed() {
            if (onboarding.welcomeDialog.atStartup && App.presets.currentPath.length === 0)
                onboarding.presetsScreen.open()
        }
    }

    Connections {
        target: App.onboarding
        function onWelcomeRequested() {
            onboarding.settingsDialog.close()
            onboarding.welcomeDialog.openAt(0)
        }
    }

    Connections {
        target: App.tour
        function onActiveChanged() {
            if (App.tour.active)
                onboarding.closeTourCallers()
        }
        function onRefused() { onboarding.closeTourCallers() }
        function onPresetsRequested() { onboarding.presetsScreen.open() }
        function onNewPresetRequested() { onboarding.presetsScreen.openForNew() }
        function onSettingsRequested(page: string) { onboarding.settingsDialog.openAt(page) }
    }
}

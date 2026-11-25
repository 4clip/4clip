pragma ComponentBehavior: Bound

import QtQuick

// Menu do sistema e janela "Sobre o 4clip" (design/mockup/About.dc.html). O AppMenu pede; aqui se
// decide como abrir. Ajustes e Atalhos esperam o diálogo aberto fechar (regra no AppMenu); Sair
// fecha a janela principal, que pergunta antes se algo está no ar. A barra do Windows e do Linux
// (AppMenuBar) fica no menuBar da janela; a do macOS (MacMenuBar) é criada aqui.
Item {
    id: systemMenu

    required property Window appWindow
    required property SettingsDialog settingsDialog
    required property ShortcutsSheet shortcutsDialog

    AboutWindow { id: aboutWindow }

    // Só na plataforma cocoa: a offscreen das capturas e dos testes não tem menu nativo.
    Instantiator {
        active: Qt.platform.pluginName === "cocoa"
        model: 1
        delegate: MacMenuBar { window: systemMenu.appWindow }
    }
    Binding {
        target: AppMenu
        property: "dialogOpen"
        value: ModalState.active
    }
    Connections {
        target: AppMenu
        function onAboutRequested() { aboutWindow.present() }
        function onPreferencesRequested() { systemMenu.settingsDialog.openAt("") }
        function onShortcutsRequested() { systemMenu.shortcutsDialog.open() }
        function onQuitRequested() { systemMenu.appWindow.close() }
    }
}

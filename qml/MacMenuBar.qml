import QtQuick
import Qt.labs.platform as Platform

// Barra de menus do macOS. Só o Qt.labs.platform dá o papel de cada item: Sobre, Ajustes e Sair
// vão para o menu "Airo" que o sistema monta (com Serviços, Ocultar Airo, Ocultar Outros e
// Mostrar Tudo, que vêm do próprio macOS). O MenuBar do QtQuick.Controls também vira barra
// nativa, mas decide o lugar pelo texto em inglês, e "Sobre o Airo" ficaria em Ajuda.
Platform.MenuBar {
    id: bar

    Platform.Menu {
        title: qsTr("Ajuda")

        Platform.MenuItem {
            text: qsTr("Sobre o Airo")
            role: Platform.MenuItem.AboutRole
            onTriggered: AppMenu.showAbout()
        }
        Platform.MenuItem {
            text: qsTr("Ajustes…")
            // Com este papel o Qt usa o texto dele; AppMenuTranslator faz virar "Ajustes…".
            role: Platform.MenuItem.PreferencesRole
            shortcut: StandardKey.Preferences
            enabled: AppMenu.dialogsAvailable
            onTriggered: AppMenu.showPreferences()
        }
        Platform.MenuItem {
            text: qsTr("Sair do Airo")
            role: Platform.MenuItem.QuitRole
            shortcut: StandardKey.Quit
            onTriggered: AppMenu.quit()
        }

        // Ficam em Ajuda (os de cima saem daqui para o menu "Airo").
        Platform.MenuItem {
            text: qsTr("Atalhos de teclado")
            enabled: AppMenu.dialogsAvailable
            onTriggered: AppMenu.showShortcuts()
        }
        Platform.MenuItem {
            text: qsTr("Site do Airo")
            onTriggered: AppMenu.openWebsite()
        }
        Platform.MenuItem {
            text: qsTr("Licenças de terceiros")
            enabled: AppMenu.noticesAvailable
            onTriggered: AppMenu.openThirdPartyNotices()
        }
    }
}

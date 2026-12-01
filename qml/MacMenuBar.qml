import QtQuick
import Qt.labs.platform as Platform

// Barra de menus do macOS. Só o Qt.labs.platform dá o papel de cada item: Sobre, Ajustes e Sair
// vão para o menu "4clip" que o sistema monta (com Serviços, Ocultar 4clip, Ocultar Outros e
// Mostrar Tudo, que vêm do próprio macOS). O MenuBar do QtQuick.Controls também vira barra
// nativa, mas decide o lugar pelo texto em inglês, e "Sobre o 4clip" ficaria em Ajuda.
Platform.MenuBar {
    id: bar

    Platform.Menu {
        title: qsTr("Ajuda")

        Platform.MenuItem {
            text: qsTr("Sobre o 4clip")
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
            text: qsTr("Sair do 4clip")
            role: Platform.MenuItem.QuitRole
            shortcut: StandardKey.Quit
            onTriggered: AppMenu.quit()
        }

        // Ficam em Ajuda (os de cima saem daqui para o menu "4clip").
        Platform.MenuItem {
            text: qsTr("Atalhos de teclado")
            enabled: AppMenu.dialogsAvailable
            onTriggered: AppMenu.showShortcuts()
        }
        Platform.MenuItem {
            text: qsTr("Site do 4clip")
            onTriggered: AppMenu.openWebsite()
        }
        Platform.MenuItem {
            text: qsTr("Licenças de terceiros")
            enabled: AppMenu.noticesAvailable
            onTriggered: AppMenu.openThirdPartyNotices()
        }
        Platform.MenuItem {
            text: qsTr("Abrir pasta de logs")
            onTriggered: AppMenu.openLogsFolder()
        }
    }
}

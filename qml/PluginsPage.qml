pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Layouts

// Configurações › Plugins: os instalados (que vêm com o 4clip e os de outros desenvolvedores, em
// processo separado) e a loja. Um plugin nunca decide o que vai ao ar.
ColumnLayout {
    id: page

    spacing: 16

    // Capturas (--open=plugin-store[:<id>]): a aba Loja, ou já a página de um plugin.
    function showStore(pluginId: string) {
        tabs.currentIndex = 1
        if (pluginId.length > 0)
            store.openPlugin(pluginId)
    }
    function showInstall(file: url) {
        tabs.currentIndex = 0
        installed.showInstall(file)
    }

    SettingsPageHeader {
        Layout.fillWidth: true
        title: qsTr("Plugins")
        description: qsTr("Recursos que não fazem parte do switcher: letras de hinos, Bíblia, placar, avisos. Um plugin nunca decide o que vai ao ar.")
    }

    TTabBar {
        id: tabs
        Layout.fillWidth: true
        labels: [qsTr("Instalados"), qsTr("Loja")]
    }

    PluginsInstalledSection {
        id: installed
        Layout.fillWidth: true
        visible: tabs.currentIndex === 0
    }

    PluginStoreSection {
        id: store
        Layout.fillWidth: true
        visible: tabs.currentIndex === 1
    }
}

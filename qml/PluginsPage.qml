pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Layouts

// Configurações › Plugins: os instalados (que vêm com o Take e os de outros desenvolvedores, em
// processo separado) e a loja. Um plugin nunca decide o que vai ao ar.
ColumnLayout {
    id: page

    spacing: 16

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
        Layout.fillWidth: true
        visible: tabs.currentIndex === 0
    }

    PluginStoreSection {
        Layout.fillWidth: true
        visible: tabs.currentIndex === 1
    }
}

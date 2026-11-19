pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Layouts

// Configurações › Plugins › Loja: catálogo da loja (cartões como inputs do switcher) e a página
// de um plugin. Sem loja (não configurada ou fora do ar), avisa e deixa instalar de arquivo.
ColumnLayout {
    id: section

    property string selectedId: ""
    readonly property string status: App.pluginStore.status
    readonly property bool hasCatalog: status === "ready" && App.pluginStore.plugins.length > 0

    spacing: 16

    function openPlugin(pluginId: string) {
        selectedId = pluginId
        App.pluginStore.loadDetails(pluginId)
    }

    onVisibleChanged: {
        if (visible && status === "idle")
            App.pluginStore.refresh()
    }

    // Atualização que pede permissões novas: o operador confere o pacote antes de instalar.
    PluginInstallDialog {
        id: confirmDialog
    }
    Connections {
        target: App.pluginStore
        function onConfirmationNeeded(file: url) { confirmDialog.show(file) }
    }

    PluginStoreAddress {
        Layout.fillWidth: true
    }

    PluginStoreNotice {
        Layout.fillWidth: true
        visible: section.status === "notConfigured" || section.status === "unavailable"
                 || (section.status === "ready" && App.pluginStore.plugins.length === 0)
        status: section.status
        reason: App.pluginStore.unavailableReason
    }

    Text {
        visible: section.status === "loading"
        text: qsTr("Buscando o catálogo…")
        color: Theme.textSecondary
        font.family: Theme.sans
        font.pixelSize: 13
    }

    Flow {
        Layout.fillWidth: true
        visible: section.hasCatalog && section.selectedId.length === 0
        spacing: 12

        Repeater {
            model: App.pluginStore.plugins

            PluginStoreCard {
                width: Math.max(220, (section.width - 24) / 3)
                onOpened: pluginId => section.openPlugin(pluginId)
            }
        }
    }

    PluginStoreDetails {
        Layout.fillWidth: true
        visible: section.selectedId.length > 0
        pluginId: section.selectedId
        entry: App.pluginStore.plugins.find(plugin => plugin.id === section.selectedId) ?? ({})
        onBack: section.selectedId = ""
    }
}

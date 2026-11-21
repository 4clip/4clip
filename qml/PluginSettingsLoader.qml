import QtQuick
import QtQuick.Layouts

// A página de configuração de um plugin instalado (QML do pacote), com o objeto de controle
// dele (réplica do controlador que roda no processo do plugin). Recarrega quando o registro muda:
// o plugin ativou, registrou a página ou o controlador chegou de novo depois de reiniciar.
Loader {
    id: settings

    required property string pluginId
    readonly property var entry: App.plugins.plugins.find(plugin => plugin.id === settings.pluginId)
    readonly property url page: settings.entry && settings.entry.active ? settings.entry.settingsPage : ""

    Layout.fillWidth: true
    active: settings.page.toString().length > 0
    visible: active
    onEntryChanged: reload()
    Component.onCompleted: reload()

    function reload() {
        if (settings.active)
            setSource(settings.page, { controller: App.plugins.controller(settings.pluginId) })
    }
}

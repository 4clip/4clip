import QtQuick
import QtQuick.Layouts

// A página de configuração de um plugin instalado (QML do pacote), com o objeto de controle
// dele (réplica do controlador que roda no processo do plugin). Recarrega só quando a página ou
// o controlador mudam (o plugin ativou, registrou a página ou reiniciou e mandou o controlador
// de novo): outra mudança da lista de plugins não apaga o que o operador está digitando.
Loader {
    id: settings

    required property string pluginId
    readonly property var entry: App.plugins.plugins.find(plugin => plugin.id === settings.pluginId)
    readonly property url page: settings.entry && settings.entry.active ? settings.entry.settingsPage : ""
    // O que está carregado agora.
    property string loadedPage: ""
    property var loadedController: null

    Layout.fillWidth: true
    active: settings.page.toString().length > 0
    visible: active
    onEntryChanged: reload()
    Component.onCompleted: reload()

    function reload() {
        const page = settings.active ? settings.page.toString() : ""
        const controller = page.length > 0 ? App.plugins.controller(settings.pluginId) : null
        if (page === settings.loadedPage && controller === settings.loadedController)
            return
        settings.loadedPage = page
        settings.loadedController = controller
        if (page.length > 0)
            setSource(settings.page, { controller: controller })
    }
}

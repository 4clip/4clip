import QtQuick
import QtQuick.Layouts

// Formulário de um input de plugin: o QML do próprio plugin. Ao adicionar, o formulário de
// criação (escreve em `settings.state` do rascunho); no painel de propriedades, a aba ao vivo
// do plugin (age no input já criado).
Loader {
    id: loader

    property InputDraftState form
    readonly property var plugin: (loader.form.draft.settings || {}).plugin || ""
    readonly property var typeId: (loader.form.draft.settings || {}).type || ""
    readonly property var type: findType()
    readonly property url source: loader.form.inputId < 0 ? (loader.type.formQml || "")
                                                       : (App.plugins.inputInfo(loader.form.inputId).tabQml || "")

    function findType() {
        const types = App.plugins.inputTypes
        for (let i = 0; i < types.length; ++i) {
            if (types[i].plugin === plugin && types[i].typeId === typeId)
                return types[i]
        }
        return {}
    }

    function reload() {
        if (source.toString().length > 0)
            setSource(source, { form: loader.form, inputId: loader.form.inputId,
                                controller: App.plugins.controller(loader.plugin) })
    }

    Layout.fillWidth: true
    onSourceChanged: reload()
    Component.onCompleted: reload()
}

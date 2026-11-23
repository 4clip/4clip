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
    // Ler inputTypes refaz a busca quando um plugin liga ou desliga.
    readonly property var type: App.plugins.inputTypes.length >= 0 ? App.plugins.inputType(loader.plugin, loader.typeId) : ({})
    readonly property url formUrl: loader.form.inputId < 0 ? (loader.type.formQml || "")
                                                       : (App.plugins.inputInfo(loader.form.inputId).tabQml || "")

    function reload() {
        if (formUrl.toString().length > 0)
            setSource(formUrl, { form: loader.form, inputId: loader.form.inputId,
                                controller: App.plugins.controller(loader.plugin) })
    }

    Layout.fillWidth: true
    onFormUrlChanged: reload()
    Component.onCompleted: reload()
}

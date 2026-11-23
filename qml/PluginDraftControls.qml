import QtQuick
import QtQuick.Layouts

// Controles do plugin sob a prévia do "Adicionar input" (InputType::draftControlsQml), ex.: as
// setas de estrofe do Hinário. Recebem `form` (o rascunho) e `controller` (o do plugin) e só
// mexem no rascunho; nada vai ao ar. Tipo sem controles: não carrega nada.
Loader {
    id: loader

    property InputDraftState form
    readonly property var plugin: (loader.form.draft.settings || {}).plugin || ""
    readonly property var typeId: (loader.form.draft.settings || {}).type || ""
    readonly property var type: findType()
    readonly property url controlsUrl: loader.form.inputId < 0 ? (loader.type.draftControlsQml || "") : ""

    function findType() {
        const types = App.plugins.inputTypes
        for (let i = 0; i < types.length; ++i) {
            if (types[i].plugin === plugin && types[i].typeId === typeId)
                return types[i]
        }
        return {}
    }

    function reload() {
        if (controlsUrl.toString().length > 0)
            setSource(controlsUrl, { form: loader.form, controller: App.plugins.controller(loader.plugin) })
        else
            source = ""
    }

    active: controlsUrl.toString().length > 0
    Layout.fillWidth: true
    onControlsUrlChanged: reload()
    Component.onCompleted: reload()
}

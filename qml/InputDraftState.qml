import QtQuick

// Rascunho de input sendo editado (diálogo de adicionar ou painel de propriedades).
// Cada alteração gera um objeto novo, para os bindings perceberem a mudança.
// `problem` é a validação feita pelo C++ (InputDraft): vazio quando dá para salvar.
QtObject {
    id: state

    property var draft: ({})

    readonly property int kind: draft.kind !== undefined ? draft.kind : -1
    readonly property string problem: kind < 0 ? "" : App.inputLibrary.check(draft)

    function value(key, fallback) {
        return draft[key] !== undefined ? draft[key] : fallback
    }

    function setting(key, fallback) {
        const settings = draft.settings || {}
        return settings[key] !== undefined ? settings[key] : fallback
    }

    function set(key, newValue) {
        const copy = Object.assign({}, draft)
        copy[key] = newValue
        draft = copy
    }

    function setSetting(key, newValue) {
        const settings = Object.assign({}, draft.settings || {})
        settings[key] = newValue
        set("settings", settings)
    }

    // Caminho local a partir da URL devolvida pelo FileDialog.
    function localPath(url) {
        return decodeURIComponent(url.toString().replace(/^file:\/\//, ""))
    }

    function fileName(path) {
        return path.split("/").pop()
    }
}

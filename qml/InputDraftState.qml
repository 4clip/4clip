import QtQuick

// Rascunho de input sendo editado (diálogo de adicionar ou painel de propriedades).
// Cada alteração gera um objeto novo, para os bindings perceberem a mudança.
// `problem` é a validação feita pelo C++ (InputDraft): vazio quando dá para salvar.
QtObject {
    id: state

    property var draft: ({})
    // Input sendo editado (-1 ao adicionar), para as regras que olham o projeto (camadas).
    property int inputId: -1

    readonly property int kind: draft.kind !== undefined ? draft.kind : -1
    readonly property string problem: kind < 0 ? "" : App.inputLibrary.check(draft, inputId)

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

    // Abas das propriedades guardadas como mapa: "image", "placement", "audio".
    function part(key, field, fallback) {
        const map = draft[key] || {}
        return map[field] !== undefined ? map[field] : fallback
    }

    function setPart(key, field, newValue) {
        const map = Object.assign({}, draft[key] || {})
        map[field] = newValue
        set(key, map)
    }

    // Caminho local a partir da URL devolvida pelo FileDialog, pelo QUrl::toLocalFile do C++:
    // tirar só o "file://" deixava "/C:/..." no Windows, um caminho que não existe.
    function localPath(url) {
        return App.presets.localPath(url)
    }

    function fileName(path) {
        return path.split("/").pop()
    }
}

import QtQuick

// Rascunho do diálogo Novo/Editar webhook. Cada alteração gera um objeto novo, para os bindings
// perceberem a mudança. `problem` é a validação do C++ (WebhookController::problem): vazio
// quando dá para salvar. Formato: o rascunho de App.webhooks.blank() / webhook(id).
QtObject {
    id: state

    property var draft: ({})
    // Webhook sendo editado; vazio ao criar.
    property string webhookId: ""

    readonly property bool editing: webhookId.length > 0
    readonly property var events: draft.events || []
    readonly property var headers: draft.headers || []
    readonly property string problem: draft.url === undefined ? "" : App.webhooks.problem(draft)

    function value(key, fallback) {
        return draft[key] !== undefined ? draft[key] : fallback
    }

    function set(key, newValue) {
        const copy = Object.assign({}, draft)
        copy[key] = newValue
        draft = copy
    }

    function hasEvent(name) {
        return events.indexOf(name) >= 0
    }

    function setEvent(name, on) {
        const others = events.filter(event => event !== name)
        set("events", on ? others.concat([name]) : others)
    }

    // Liga ou desliga de uma vez os eventos de um grupo (Todos/Nenhum).
    function setEvents(names, on) {
        const others = events.filter(event => names.indexOf(event) < 0)
        set("events", on ? others.concat(names) : others)
    }

    function setHeader(index, field, text) {
        const copy = headers.map(header => Object.assign({}, header))
        copy[index][field] = text
        set("headers", copy)
    }

    function addHeader() {
        set("headers", headers.concat([{ name: "", value: "" }]))
    }

    function removeHeader(index) {
        set("headers", headers.filter((header, i) => i !== index))
    }
}

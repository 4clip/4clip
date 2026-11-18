import QtQuick

// Nomes das permissões da API (colunas de "Permissões por token" no mockup ApiWebsocket), pelas
// chaves do C++ ("read", "inputs"...). Um lugar só para a tabela e o cartão de pareamento.
QtObject {
    function label(key) {
        switch (key) {
        case "read": return qsTr("Leitura")
        case "inputs": return qsTr("Inputs")
        case "broadcast": return qsTr("Transmissão")
        case "audio": return qsTr("Áudio")
        }
        return key
    }

    // [{key, label}] na ordem das chaves.
    function columns(keys) {
        return keys.map(key => ({ key: key, label: label(key) }))
    }

    // "Leitura, Inputs e Áudio".
    function list(keys) {
        const labels = keys.map(key => label(key))
        if (labels.length < 2)
            return labels.join("")
        return qsTr("%1 e %2").arg(labels.slice(0, -1).join(qsTr(", "))).arg(labels[labels.length - 1])
    }
}

import QtQuick

// Textos das listas de fontes e destinos das saídas. Ficam no QML (e não no C++) para o
// idioma trocar ao vivo: as listas trazem só chaves, números e nomes.
QtObject {
    function source(choice) {
        switch (choice.kind) {
        case "program": return qsTr("Program")
        case "preview": return qsTr("Preview")
        case "multiview": return qsTr("Multiview")
        case "input": return qsTr("Input %1 · %2").arg(choice.number).arg(choice.name)
        default: return qsTr("Tela preta")
        }
    }

    function sources(choices) {
        return choices.map(choice => ({ id: choice.id, name: source(choice) }))
    }

    // Indisponível: o motivo vem como chave (choice.reason); sem o NDI instalado o texto já diz
    // o que fazer. Curto ("NDI · ..."): o combo da coluna DESTINO cortava o "NDI Tools" de
    // "NDI na rede · instale o NDI Tools".
    function destination(choice) {
        const label = destinationName(choice)
        if (choice.available)
            return label
        switch (choice.reason) {
        case "ndiMissing": return qsTr("NDI · instale o NDI Tools")
        case "ndiIncomplete": return qsTr("NDI · atualize o NDI Tools")
        default: return qsTr("%1 · indisponível").arg(label)
        }
    }

    // Algum destino NDI está indisponível porque falta o NDI (ou ele é antigo demais).
    function needsNdi(choices) {
        return choices.some(choice => choice.reason === "ndiMissing" || choice.reason === "ndiIncomplete")
    }

    function destinationName(choice) {
        switch (choice.kind) {
        case "auto": return qsTr("Tela cheia · segundo monitor (automático)")
        case "screen": return screenName(choice)
        case "window": return qsTr("Janela (para testar com um monitor)")
        case "ndi": return qsTr("NDI na rede")
        case "sdi": return qsTr("Placa SDI/HDMI")
        default: return qsTr("Câmera virtual (Zoom, Meet)")
        }
    }

    function screenName(choice) {
        if (!choice.connected)
            return qsTr("Tela cheia · %1 (desconectado)").arg(choice.name)
        if (choice.primary)
            return qsTr("Tela cheia · Monitor %1 (%2, onde está o 4clip)").arg(choice.number).arg(choice.name)
        return qsTr("Tela cheia · Monitor %1 (%2)").arg(choice.number).arg(choice.name)
    }

    function destinations(choices) {
        return choices.map(choice => ({ id: choice.id, name: destination(choice), available: choice.available }))
    }
}

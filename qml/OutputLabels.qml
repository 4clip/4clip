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

    function destination(choice) {
        const label = destinationName(choice)
        return choice.available ? label : qsTr("%1 · indisponível").arg(label)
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
            return qsTr("Tela cheia · Monitor %1 (%2, onde está o Take)").arg(choice.number).arg(choice.name)
        return qsTr("Tela cheia · Monitor %1 (%2)").arg(choice.number).arg(choice.name)
    }

    function destinations(choices) {
        return choices.map(choice => ({ id: choice.id, name: destination(choice), available: choice.available }))
    }
}

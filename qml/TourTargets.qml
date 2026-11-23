pragma Singleton
import QtQuick

// Os elementos da tela que o tour pode destacar, pelo nome (App.tour.target). Cada um se
// registra com um TourTarget ao lado dele; o TourOverlay procura aqui o retângulo do passo.
QtObject {
    // nome → TourTarget. Trocado inteiro a cada mudança para avisar quem lê `targets`.
    property var targets: ({})
    // Um diálogo aberto destaca o passo por conta própria (TourSpotlight): o contorno e o cartão
    // do TourOverlay, que ficariam sob o diálogo, somem enquanto isso.
    property bool dialogSpotlight: false

    function add(target) {
        const next = Object.assign({}, targets)
        next[target.name] = target
        targets = next
    }

    function remove(target) {
        if (targets[target.name] !== target)
            return
        const next = Object.assign({}, targets)
        delete next[target.name]
        targets = next
    }

    function find(name) {
        return name.length > 0 ? targets[name] ?? null : null
    }

    // Recorte do alvo `name` nas coordenadas de `space`, com `padding` de folga em volta; null se
    // o alvo não existe ou não está na tela.
    function holeIn(name, space, padding) {
        const target = find(name)
        const rect = target ? target.rectIn(space) : null
        return rect ? Qt.rect(rect.x - padding, rect.y - padding, rect.width + 2 * padding,
                              rect.height + 2 * padding) : null
    }
}

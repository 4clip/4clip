pragma Singleton
import QtQuick

// Os elementos da tela que o tour pode destacar, pelo nome (App.tour.target). Cada um se
// registra com um TourTarget ao lado dele; o TourOverlay procura aqui o retângulo do passo.
QtObject {
    // nome → TourTarget. Trocado inteiro a cada mudança para avisar quem lê `targets`.
    property var targets: ({})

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
}

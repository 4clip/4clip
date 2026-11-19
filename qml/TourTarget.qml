import QtQuick

// Marca um elemento real da tela como alvo do tour (design/mockup/OnboardingTour). Não desenha
// nada nem entra no layout (é um QtObject): declare ao lado do elemento.
//   TourTarget { name: "addInput"; item: addButton }
//   TourTarget { name: "outputs"; item: recordButton; through: streamButton } (os dois juntos)
QtObject {
    id: target

    // O mesmo nome da tabela de passos (TourSteps.cpp).
    required property string name
    required property Item item
    // Opcional: o recorte vai do `item` até este outro elemento.
    property Item through: null
    // Desligado (ex.: a grade escondida pela Programação): o cartão fica no centro.
    property bool available: true

    // Retângulo do alvo nas coordenadas de `space`; null se não está na tela agora.
    function rectIn(space) {
        if (!available || !item || !item.visible || item.width <= 0)
            return null
        const first = item.mapToItem(space, 0, 0, item.width, item.height)
        if (!through || !through.visible)
            return first
        const last = through.mapToItem(space, 0, 0, through.width, through.height)
        const left = Math.min(first.x, last.x)
        const top = Math.min(first.y, last.y)
        return Qt.rect(left, top, Math.max(first.x + first.width, last.x + last.width) - left,
                       Math.max(first.y + first.height, last.y + last.height) - top)
    }

    Component.onCompleted: TourTargets.add(target)
    Component.onDestruction: TourTargets.remove(target)
}

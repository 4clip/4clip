pragma ComponentBehavior: Bound

import QtQuick

// Camada do tour sobre a janela principal (design/mockup/OnboardingTour): véu escuro com um
// recorte no elemento do passo (TourTarget), contorno de acento, faixa do modo treino (abaixo
// da barra de cima, fora do recorte) e o cartão do passo perto do alvo. O véu é feito de quatro retângulos em volta do recorte: o
// clique no elemento destacado passa (o operador faz a ação de verdade) e o resto fica
// bloqueado (o teclado fica no cartão: Tab circula pelos botões dele). Diálogos (Popup) abrem
// por cima de tudo, como sempre. Os atalhos do switcher continuam valendo (o passo 5 ensina o
// CUT); gravar e transmitir são recusados no C++ pelo modo treino.
Item {
    id: overlay

    readonly property int holePadding: 6
    readonly property int gap: 16
    readonly property int margin: 16
    // Recorte do alvo (com folga) nas coordenadas da camada; null: sem alvo, cartão no centro.
    property var hole: null
    readonly property rect cut: hole ? hole : Qt.rect(0, height, 0, 0)
    readonly property point cardAt: cardPosition()
    readonly property int bandGap: 10
    // Faixa do modo treino: logo abaixo da barra de cima, como no mockup; se ali ela cobrir o
    // recorte ou o cartão (passo 5, transições), vai para logo acima do rodapé.
    property real bandY: margin

    visible: App.tour.active

    // O alvo muda de lugar com o redimensionamento e as divisões: relido a cada pouco.
    function refresh() {
        const target = TourTargets.find(App.tour.target)
        const rect = target ? target.rectIn(overlay) : null
        const next = rect ? Qt.rect(rect.x - holePadding, rect.y - holePadding,
                                    rect.width + 2 * holePadding, rect.height + 2 * holePadding) : null
        if (String(next) !== String(hole))
            hole = next
        bandY = bandPosition()
    }

    function edge(name) {
        const target = TourTargets.find(name)
        return target ? target.rectIn(overlay) : null
    }

    function overlaps(a, b) {
        return b !== null && a.x < b.x + b.width && b.x < a.x + a.width
               && a.y < b.y + b.height && b.y < a.y + a.height
    }

    function bandFits(y) {
        const area = Qt.rect(band.x, y, band.width, band.height)
        return !overlaps(area, hole) && !overlaps(area, Qt.rect(card.x, card.y, card.width, card.height))
    }

    function bandPosition() {
        const top = edge("topBar")
        const below = top ? top.y + top.height + bandGap : margin
        if (bandFits(below))
            return below
        const bottom = edge("footerBar")
        return bottom ? bottom.y - bandGap - band.height : height - margin - band.height
    }

    function clamp(value, low, high) {
        return Math.max(low, Math.min(value, high))
    }

    // À direita do alvo, à esquerda, acima ou abaixo, nessa ordem; sem alvo, no centro.
    function cardPosition() {
        const w = card.width
        const h = card.height
        if (!hole)
            return Qt.point(Math.round((width - w) / 2), Math.round((height - h) / 2))
        const y = clamp(hole.y, margin, height - h - margin)
        const x = clamp(hole.x, margin, width - w - margin)
        if (hole.x + hole.width + gap + w <= width - margin)
            return Qt.point(hole.x + hole.width + gap, y)
        if (hole.x - gap - w >= margin)
            return Qt.point(hole.x - gap - w, y)
        if (hole.y - gap - h >= margin)
            return Qt.point(x, hole.y - gap - h)
        if (hole.y + hole.height + gap + h <= height - margin)
            return Qt.point(x, hole.y + hole.height + gap)
        return Qt.point(width - w - margin, height - h - margin)
    }

    // As janelas nativas de vídeo ficariam por cima do véu: elas se suspendem enquanto ele
    // estiver na tela (sem contar como diálogo, para os atalhos seguirem valendo).
    Binding {
        target: ModalState
        property: "videoCovered"
        value: overlay.visible
    }

    component VeilPart: Rectangle {
        color: Theme.scrimStrong
        MouseArea {
            anchors.fill: parent
            acceptedButtons: Qt.AllButtons
            hoverEnabled: true
            onWheel: wheel => wheel.accepted = true
        }
    }

    VeilPart { x: 0; y: 0; width: overlay.width; height: Math.max(0, overlay.cut.y) }
    VeilPart {
        x: 0
        y: overlay.cut.y + overlay.cut.height
        width: overlay.width
        height: Math.max(0, overlay.height - y)
    }
    VeilPart { x: 0; y: overlay.cut.y; width: Math.max(0, overlay.cut.x); height: overlay.cut.height }
    VeilPart {
        x: overlay.cut.x + overlay.cut.width
        y: overlay.cut.y
        width: Math.max(0, overlay.width - x)
        height: overlay.cut.height
    }

    // Contorno do recorte: anel claro por fora, borda de acento por dentro.
    Rectangle {
        visible: overlay.hole !== null
        x: overlay.cut.x - 4
        y: overlay.cut.y - 4
        width: overlay.cut.width + 8
        height: overlay.cut.height + 8
        radius: 14
        color: "transparent"
        border.width: 4
        border.color: Qt.alpha(Theme.accent, 0.25)
    }
    Rectangle {
        visible: overlay.hole !== null
        x: overlay.cut.x
        y: overlay.cut.y
        width: overlay.cut.width
        height: overlay.cut.height
        radius: 10
        color: "transparent"
        border.width: 2
        border.color: Theme.accent
    }

    TrainingBand {
        id: band
        anchors.horizontalCenter: parent.horizontalCenter
        y: overlay.bandY
        visible: App.training.active
    }

    TourCard {
        id: card
        x: overlay.cardAt.x
        y: overlay.cardAt.y
        texts: TourStepTexts {}
    }

    Timer {
        interval: 200
        repeat: true
        triggeredOnStart: true
        running: overlay.visible
        onTriggered: overlay.refresh()
    }

    Connections {
        target: App.tour
        function onStepChanged() {
            overlay.refresh()
            Qt.callLater(card.focusMain)
        }
        function onActiveChanged() {
            if (App.tour.active)
                Qt.callLater(card.focusMain)
        }
    }
}

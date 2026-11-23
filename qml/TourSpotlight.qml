import QtQuick

// Destaque do tour dentro de um diálogo. Diálogos são Popup e abrem acima do TourOverlay; cada
// um que o tour usa hospeda o seu: escurece de leve o resto e contorna o controle do TourTarget
// `target`. Não bloqueia nada (sem MouseArea): o operador troca de câmera, de nome ou cancela.
Item {
    id: spotlight

    // Nome do TourTarget; vazio: nada a destacar.
    property string target
    // Só procura o alvo com o diálogo aberto. Não depende de `visible`, que depende do recorte.
    property bool active: false
    readonly property bool pointing: active && target.length > 0
    readonly property int holePadding: 4
    // Recorte do alvo (com folga) nas coordenadas da camada; null: alvo fora da tela.
    property var hole: null
    readonly property rect cut: hole ? hole : Qt.rect(0, height, 0, 0)

    visible: pointing && hole !== null
    clip: true

    function refresh() {
        const next = TourTargets.holeIn(target, spotlight, holePadding)
        if (String(next) !== String(hole))
            hole = next
    }

    onTargetChanged: refresh()

    // O TourOverlay esconde o contorno e o cartão dele enquanto este aponta.
    Binding {
        target: TourTargets
        property: "dialogSpotlight"
        value: true
        when: spotlight.pointing
    }

    TourCutout {
        anchors.fill: parent
        cut: spotlight.cut
        part: Rectangle { color: Qt.alpha(Theme.scrim, 0.35) }
    }

    TourRing { area: spotlight.cut }

    // O alvo muda de lugar ao rolar, trocar de tipo ou redimensionar: relido a cada pouco.
    Timer {
        interval: 200
        repeat: true
        triggeredOnStart: true
        running: spotlight.pointing
        onTriggered: spotlight.refresh()
    }
}

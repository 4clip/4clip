import QtQuick

// Contorno do recorte do tour (mockup OnboardingTour): anel claro por fora, borda de acento por
// dentro. Usado no TourOverlay (janela principal) e no TourSpotlight (dentro de um diálogo).
Item {
    id: ring

    // O recorte, nas coordenadas do pai.
    property rect area

    x: area.x
    y: area.y
    width: area.width
    height: area.height

    Rectangle {
        anchors.fill: parent
        anchors.margins: -4
        radius: 14
        color: "transparent"
        border.width: 4
        border.color: Qt.alpha(Theme.accent, 0.25)
    }
    Rectangle {
        anchors.fill: parent
        radius: 10
        color: "transparent"
        border.width: 2
        border.color: Theme.accent
    }
}

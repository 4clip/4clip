import QtQuick

// Quatro partes em volta do recorte do tour, deixando o recorte livre: o véu do TourOverlay
// (bloqueia cliques) e o escurecimento do TourSpotlight (não bloqueia). Cada parte é uma cópia
// de `part`, esticada no lugar dela.
Item {
    id: cutout

    // O recorte, nas coordenadas deste item. Vazio abaixo da borda de baixo: tudo coberto.
    property rect cut
    required property Component part

    Loader {
        sourceComponent: cutout.part
        x: 0
        y: 0
        width: cutout.width
        height: Math.max(0, cutout.cut.y)
    }
    Loader {
        sourceComponent: cutout.part
        x: 0
        y: cutout.cut.y + cutout.cut.height
        width: cutout.width
        height: Math.max(0, cutout.height - y)
    }
    Loader {
        sourceComponent: cutout.part
        x: 0
        y: cutout.cut.y
        width: Math.max(0, cutout.cut.x)
        height: cutout.cut.height
    }
    Loader {
        sourceComponent: cutout.part
        x: cutout.cut.x + cutout.cut.width
        y: cutout.cut.y
        width: Math.max(0, cutout.width - x)
        height: cutout.cut.height
    }
}

import QtQuick
import QtQuick.Templates as T

// Avisa o ModalState quando o popup abre e fecha, e onde ele está. Declare dentro de cada Popup
// ou Drawer da janela principal:   ModalTracker { watched: dialog }
// Diálogo modal que escurece a janela suspende todo vídeo nativo; os outros popups suspendem só
// o monitor que eles cobrem (o retângulo vai para ModalState.popupRects).
QtObject {
    id: tracker

    // Tipo-base dos templates: aceita Popup, Drawer e Dialog de qualquer estilo.
    property T.Popup watched
    property bool counted: false
    property bool dimCounted: false

    function sync() {
        const open = !!watched && watched.visible
        const dims = open && watched.modal && watched.dim
        if (open !== counted)
            ModalState.openCount += open ? 1 : -1
        if (dims !== dimCounted)
            ModalState.dimmedCount += dims ? 1 : -1
        counted = open
        dimCounted = dims
        syncRect()
    }

    // O desenho do popup (fundo, ou o conteúdo sem fundo), já na posição final dentro da janela.
    function syncRect() {
        if (!counted || dimCounted) {
            ModalState.clearPopupRect(tracker)
            return
        }
        const box = watched.background ? watched.background : watched.contentItem
        if (box)
            ModalState.setPopupRect(tracker, box.mapToItem(null, 0, 0, box.width, box.height))
    }

    onWatchedChanged: sync()
    Component.onDestruction: {
        if (counted)
            ModalState.openCount -= 1
        if (dimCounted)
            ModalState.dimmedCount -= 1
        ModalState.clearPopupRect(tracker)
    }

    property Connections watcher: Connections {
        target: tracker.watched
        function onVisibleChanged() { tracker.sync() }
        function onOpened() { tracker.syncRect() }
        function onXChanged() { tracker.syncRect() }
        function onYChanged() { tracker.syncRect() }
        function onWidthChanged() { tracker.syncRect() }
        function onHeightChanged() { tracker.syncRect() }
    }
}

import QtQuick
import QtQuick.Templates as T

// Avisa o ModalState quando o popup abre e fecha. Declare dentro de cada Popup ou Drawer
// da janela principal:   ModalTracker { watched: dialog }
QtObject {
    id: tracker

    // Tipo-base dos templates: aceita Popup, Drawer e Dialog de qualquer estilo.
    property T.Popup watched
    property bool counted: false

    function sync() {
        const open = !!watched && watched.visible
        if (open && !counted) {
            ModalState.openCount += 1
            counted = true
        } else if (!open && counted) {
            ModalState.openCount -= 1
            counted = false
        }
    }

    onWatchedChanged: sync()
    Component.onDestruction: {
        if (counted)
            ModalState.openCount -= 1
    }

    property Connections watcher: Connections {
        target: tracker.watched
        function onVisibleChanged() { tracker.sync() }
    }
}

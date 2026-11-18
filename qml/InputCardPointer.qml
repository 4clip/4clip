import QtQuick

// Mouse na miniatura do cartão: clique manda ao preview, duplo clique leva ao ar, Cmd/Ctrl- e
// Shift-clique só selecionam, arrastar leva o cartão (a grade decide onde cai) e o botão
// direito abre as propriedades.
Item {
    id: pointer

    property int inputId: -1
    signal clicked(int inputId)
    signal toggleRequested(int inputId)
    signal extendRequested(int inputId)
    signal dragStarted(int inputId)
    signal dragMoved(point scenePosition)
    signal dragFinished()
    signal propertiesRequested(int inputId)

    TapHandler {
        acceptedModifiers: Qt.NoModifier
        onTapped: {
            App.switcher.selectPreview(pointer.inputId)
            pointer.clicked(pointer.inputId)
        }
        onDoubleTapped: {
            App.switcher.selectPreview(pointer.inputId)
            App.switcher.quickPlay()
        }
    }

    // Cmd-clique no macOS (Ctrl nos outros sistemas).
    TapHandler {
        acceptedModifiers: Qt.ControlModifier
        onTapped: pointer.toggleRequested(pointer.inputId)
    }

    TapHandler {
        acceptedModifiers: Qt.ShiftModifier
        onTapped: pointer.extendRequested(pointer.inputId)
    }

    DragHandler {
        id: drag
        target: null
        acceptedButtons: Qt.LeftButton
        cursorShape: Qt.ClosedHandCursor
        // A etiqueta vai para o ponteiro ANTES de o arraste começar: senão o primeiro
        // "entrar" das áreas de soltar usa a posição antiga dela (aba errada, índice -1).
        onActiveChanged: {
            if (active) {
                pointer.dragMoved(centroid.scenePosition)
                pointer.dragStarted(pointer.inputId)
            } else {
                pointer.dragFinished()
            }
        }
        onCentroidChanged: {
            if (active)
                pointer.dragMoved(centroid.scenePosition)
        }
    }

    HoverHandler { cursorShape: drag.active ? Qt.ClosedHandCursor : Qt.PointingHandCursor }

    TapHandler {
        acceptedButtons: Qt.RightButton
        onTapped: pointer.propertiesRequested(pointer.inputId)
    }
}

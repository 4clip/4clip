import QtQuick
import QtQuick.Window

// Saída do program para o telão. Com dois monitores, abre em tela cheia no segundo;
// com um só, abre como janela para não cobrir a tela do operador.
Window {
    id: output

    // qmllint disable missing-property
    // Qt.application.screens existe (Qt 6); o qmllint é que ainda não conhece a propriedade.
    readonly property bool hasSecondScreen: Qt.application.screens.length > 1
    readonly property var targetScreen: hasSecondScreen ? Qt.application.screens[1] : Qt.application.screens[0]
    // qmllint enable missing-property

    title: qsTr("Take · Saída")
    color: "#000000"
    // Com os monitores numa área de trabalho única (normal no macOS e Windows), só `screen`
    // não move a janela: a posição precisa estar dentro do monitor de destino.
    x: targetScreen.virtualX + (hasSecondScreen ? 0 : 40)
    y: targetScreen.virtualY + (hasSecondScreen ? 0 : 40)
    width: 960
    height: 540
    screen: targetScreen
    flags: hasSecondScreen ? Qt.FramelessWindowHint | Qt.Window : Qt.Window

    visibility: App.output.fullscreenOutput
                ? (hasSecondScreen ? Window.FullScreen : Window.Windowed)
                : Window.Hidden

    onClosing: App.output.fullscreenOutput = false

    ProgramComposite {
        id: composite
        anchors.centerIn: parent
        width: Math.min(parent.width, parent.height * 16 / 9)
        height: width * 9 / 16
    }

    ThumbnailView {
        anchors.fill: composite
        visible: output.visible && !surface.active
        host: App.thumbnails
        target: VideoTarget.Program
    }

    VideoSurface {
        id: surface
        anchors.fill: composite
        host: App.displays
        target: VideoTarget.Program
    }

    Shortcut {
        sequence: "Esc"
        onActivated: App.output.fullscreenOutput = false
    }
}

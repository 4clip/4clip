import QtQuick

// T-bar: arraste a alça para levar o preview ao ar. Só a alça arrasta (clicar no trilho não
// faz nada, para não disparar transição sem querer). A posição desenhada vem do switcher
// (App.switcher.tbarHandle): a barra fica onde terminou e a próxima vai no sentido contrário.
// Soltar perto do fim completa, perto do começo cancela, no meio segura a mistura.
Item {
    id: root

    readonly property int handleWidth: 34
    readonly property int handleHeight: 16
    readonly property real travel: Math.max(1, height - handleHeight)
    readonly property real handleY: App.switcher.tbarHandle * travel

    implicitWidth: handleWidth + 8
    implicitHeight: 160

    Accessible.role: Accessible.Slider
    Accessible.name: qsTr("T-bar de transição")
    Accessible.description: App.switcher.transitioning && !App.switcher.busy
                            ? qsTr("Transição em %1%").arg(Math.round(App.switcher.transitionPosition * 100))
                            : qsTr("Setas movem a barra; Enter completa a transição")

    Rectangle {
        anchors.horizontalCenter: parent.horizontalCenter
        y: root.handleHeight / 2
        width: 4
        height: root.travel
        radius: 2
        color: Theme.panelBorder

        // Parte já percorrida pela transição manual em andamento (de onde partiu até a alça).
        Rectangle {
            visible: App.switcher.transitioning && !App.switcher.busy
            width: parent.width
            radius: 2
            color: Theme.accent
            y: Math.min(root.startHandle * root.travel, root.handleY)
            height: Math.abs(root.handleY - root.startHandle * root.travel)
        }
    }

    // De onde a transição manual partiu (0 = topo, 1 = base). Proporção, não pixels: o
    // preenchimento acompanha se a área mudar de tamanho no meio da transição.
    property real startHandle: 0
    Connections {
        target: App.switcher
        function onTransitioningChanged() {
            if (App.switcher.transitioning)
                root.startHandle = App.switcher.tbarHandle < 0.5 ? 0 : 1
        }
    }

    // Teclado: setas movem 10% (como arrastar); Enter completa; Esc solta (cancela se perto
    // do começo, segura no meio). Soltar a seta não completa sozinho.
    readonly property real keyStep: 0.1
    activeFocusOnTab: true
    Keys.onDownPressed: App.switcher.moveTBar(App.switcher.tbarHandle + keyStep)
    Keys.onUpPressed: App.switcher.moveTBar(App.switcher.tbarHandle - keyStep)
    Keys.onReturnPressed: {
        App.switcher.moveTBar(App.switcher.tbarHandle < 0.5 ? 1 : 0)
        App.switcher.releaseTBar()
    }
    Keys.onEscapePressed: App.switcher.releaseTBar()
    onActiveFocusChanged: if (!activeFocus) App.switcher.releaseTBar()

    Rectangle {
        id: handle
        anchors.horizontalCenter: parent.horizontalCenter
        y: root.handleY
        width: root.handleWidth
        height: root.handleHeight
        radius: 3
        color: drag.active ? Theme.tbarHandleActive : Theme.textButton
        border.color: root.activeFocus ? Theme.accentText : Theme.window
        border.width: root.activeFocus ? 2 : 1
        opacity: App.switcher.busy ? 0.5 : 1.0

        Rectangle {
            anchors.centerIn: parent
            width: parent.width - 8
            height: 1
            color: Theme.textTertiary
        }

        HoverHandler { cursorShape: drag.active ? Qt.ClosedHandCursor : Qt.OpenHandCursor }

        DragHandler {
            id: drag
            target: null
            enabled: !App.switcher.busy
            yAxis.enabled: true
            xAxis.enabled: false
            // Posição pelo ponteiro na cena (a alça se move junto; medir nela faria a conta andar).
            onCentroidChanged: {
                if (!active)
                    return
                const y = root.mapFromItem(null, centroid.scenePosition).y - root.handleHeight / 2
                App.switcher.moveTBar(Math.max(0, Math.min(1, y / root.travel)))
            }
            onActiveChanged: if (!active) App.switcher.releaseTBar()
        }
    }
}

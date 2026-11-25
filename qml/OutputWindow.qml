pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Layouts
import QtQuick.Window

// Janela de uma saída externa (delegate de App.externalOutputs.outputs): tela cheia no monitor
// escolhido ou janela comum. Abrir, fechar e onde abrir é decidido pelo controlador.
Window {
    id: output

    required property int index
    required property int number
    required property string sourceKind
    required property int inputId
    required property bool showsWindow
    required property bool fullscreen
    required property int screenIndex

    // qmllint disable missing-property
    // Qt.application.screens existe (Qt 6); o qmllint é que ainda não conhece a propriedade.
    readonly property var screens: Qt.application.screens
    // qmllint enable missing-property
    readonly property var targetScreen: screenIndex >= 0 && screenIndex < screens.length ? screens[screenIndex] : screens[0]
    // Janelas comuns em cascata, para duas saídas em janela não ficarem uma sobre a outra.
    readonly property int cascade: fullscreen ? 0 : 40 + index * 32

    // O que muda o lugar da janela. A troca é aplicada na volta do laço de eventos: ao ligar
    // ou desligar um monitor o modelo muda antes de Qt.application.screens ser atualizado,
    // e o índice apontaria para a lista velha.
    readonly property var placement: [showsWindow, fullscreen, screenIndex, screens.length]

    // Põe a janela onde o controlador mandou. No macOS uma janela em tela cheia (num Space
    // próprio) ignora troca de monitor e posição: ela sai da tela cheia (Hidden) e volta no
    // monitor novo na rodada seguinte.
    function applyPlacement() {
        if (!showsWindow) {
            visibility = Window.Hidden
            return
        }
        const target = targetScreen
        if (visibility === Window.FullScreen && screen !== target) {
            visibility = Window.Hidden
            Qt.callLater(output.applyPlacement)
            return
        }
        flags = fullscreen ? Qt.FramelessWindowHint | Qt.Window : Qt.Window
        screen = target
        // Com os monitores numa área de trabalho única (normal no macOS e Windows), só `screen`
        // não move a janela: a posição precisa estar dentro do monitor de destino.
        x = target.virtualX + cascade
        y = target.virtualY + cascade
        visibility = fullscreen ? Window.FullScreen : Window.Windowed
    }

    title: qsTr("4clip · Saída %1").arg(number)
    color: Theme.video
    width: 960
    height: 540
    visibility: Window.Hidden

    onPlacementChanged: Qt.callLater(output.applyPlacement)
    Component.onCompleted: applyPlacement()
    onClosing: App.externalOutputs.setActive(index, false)

    Loader {
        anchors.fill: parent
        active: output.visible
        sourceComponent: output.sourceKind === "multiview" ? multiview : single
    }

    // O cursor some em tela cheia (telão, técnica).
    MouseArea {
        anchors.fill: parent
        acceptedButtons: Qt.NoButton
        cursorShape: output.fullscreen ? Qt.BlankCursor : Qt.ArrowCursor
    }

    Shortcut {
        sequence: "Esc"
        onActivated: App.externalOutputs.setActive(output.index, false)
    }

    Component {
        id: single
        Item {
            OutputVideo {
                anchors.centerIn: parent
                width: Math.min(parent.width, parent.height * 16 / 9)
                height: width * 9 / 16
                visible: output.sourceKind !== "none"
                sourceKind: output.sourceKind
                inputId: output.inputId
                nativeVideo: true
                compact: false
            }
        }
    }

    // A hora fica numa faixa acima dos quadros: o vídeo nativo cobriria o que fosse por cima.
    Component {
        id: multiview
        ColumnLayout {
            spacing: 0
            Item {
                Layout.fillWidth: true
                Layout.preferredHeight: App.multiview.clock ? clock.height + 12 : 0
                MultiviewClock {
                    id: clock
                    anchors.right: parent.right
                    anchors.rightMargin: 8
                    anchors.verticalCenter: parent.verticalCenter
                    visible: App.multiview.clock
                    textSize: 16
                }
            }
            MultiviewGrid {
                Layout.fillWidth: true
                Layout.fillHeight: true
                radius: 0
                border.width: 0
                nativeVideo: true
            }
        }
    }
}

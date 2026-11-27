pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Layouts
import QtQuick.Shapes

// Controles de mídia sob um monitor. Vídeo e Lista: voltar, tocar/pausar, avançar, repetir,
// tempo decorrido, barra para ir a um ponto (clique ou arraste) e tempo restante. Slides:
// página anterior, "2 / 9" e próxima. Input de plugin que informa a posição (Hinário): o mesmo,
// tela a tela, pelas ações do plugin. A altura é sempre a mesma (sem mídia, fica vazio): se
// mudasse com o input em preview, a grade embaixo pularia entre os dois cliques de um duplo clique.
// As regras (o que cada botão faz, limites, formato do tempo) ficam em App.media.
Item {
    id: root

    property int inputId: -1
    // false sob o preview: a libobs só toca o que está no ar e recomeça o vídeo ao entrar no ar,
    // então tocar, ir para um ponto ou trocar de item no preview não teria efeito. Ali o vídeo só
    // mostra tempo e duração. Etapa futura: preparar o vídeo no preview (ponto de início).
    // Slides seguem trocando de página: a página escolhida no preview vale ao ir para o ar.
    property bool playable: true
    property var status: ({})

    readonly property bool steps: status.slides === true || status.pluginSteps === true
    readonly property bool hasMedia: status.timeline === true || status.stepping === true || steps

    implicitHeight: 32
    implicitWidth: 0

    function refresh() { status = App.media.status(inputId) }

    onInputIdChanged: refresh()
    Component.onCompleted: refresh()

    Connections {
        target: App.media
        function onChanged(changedId: int) {
            if (changedId === root.inputId)
                root.refresh()
        }
    }

    // Botão de ícone 32 × 32; o desenho vem de um caminho SVG numa caixa 12 × 12.
    component IconButton: Rectangle {
        id: button

        property string iconPath
        property string glyph
        property bool active: false
        // Botão de liga/desliga (↻): o leitor de tela anuncia o estado (`active`) junto do nome.
        property bool toggle: false
        property string accessibleName
        signal activated

        implicitWidth: 32
        implicitHeight: 32
        radius: Theme.radiusControl
        color: area.pressed ? Theme.selected : (area.containsMouse && enabled ? Theme.button : "transparent")
        border.color: active ? Theme.accent : "transparent"
        opacity: enabled ? 1.0 : 0.4
        Accessible.role: Accessible.Button
        Accessible.name: accessibleName
        Accessible.checkable: toggle
        Accessible.checked: toggle && active
        Accessible.onPressAction: button.activated()

        Shape {
            visible: button.iconPath.length > 0
            anchors.centerIn: parent
            width: 12
            height: 12
            preferredRendererType: Shape.CurveRenderer

            ShapePath {
                strokeWidth: 0
                strokeColor: "transparent"
                fillColor: button.active ? Theme.accentText : Theme.textButton
                PathSvg { path: button.iconPath }
            }
        }

        Text {
            visible: button.glyph.length > 0
            anchors.centerIn: parent
            text: button.glyph
            color: button.active ? Theme.accentText : Theme.textButton
            font.family: Theme.sans
            font.pixelSize: 15
            font.weight: Font.DemiBold
        }

        MouseArea {
            id: area
            anchors.fill: parent
            hoverEnabled: true
            cursorShape: Qt.PointingHandCursor
            onClicked: button.activated()
        }
    }

    component TimeText: Text {
        color: Theme.textSecondary
        font.family: Theme.mono
        font.pixelSize: 11
        horizontalAlignment: Text.AlignHCenter
        Layout.minimumWidth: 40
    }

    // Barra de progresso: clique vai para o ponto; arrastar move a marca e solta no ponto escolhido.
    component Scrubber: Item {
        id: scrubber

        readonly property real shown: drag.pressed ? drag.fraction : (root.status.progress ?? 0)

        implicitHeight: 32
        enabled: root.playable && root.status.seekable === true
        Accessible.role: Accessible.Slider
        Accessible.name: qsTr("Posição da mídia")

        Rectangle {
            id: track
            anchors.verticalCenter: parent.verticalCenter
            width: parent.width
            height: drag.containsMouse || drag.pressed ? 6 : 4
            radius: height / 2
            color: Theme.field
            border.color: Theme.fieldBorder

            Rectangle {
                width: track.width * scrubber.shown
                height: parent.height
                radius: parent.radius
                color: Theme.accent
            }
        }

        Rectangle {
            visible: scrubber.enabled && (drag.containsMouse || drag.pressed)
            x: track.width * scrubber.shown - width / 2
            anchors.verticalCenter: parent.verticalCenter
            width: 12
            height: 12
            radius: 6
            color: Theme.accentTextStrong
        }

        MouseArea {
            id: drag

            property real fraction: 0

            anchors.fill: parent
            hoverEnabled: true
            cursorShape: scrubber.enabled ? Qt.PointingHandCursor : Qt.ArrowCursor
            onPressed: mouse => fraction = Math.max(0, Math.min(1, mouse.x / width))
            onPositionChanged: mouse => { if (pressed) fraction = Math.max(0, Math.min(1, mouse.x / width)) }
            onReleased: App.media.seek(root.inputId, Math.round(fraction * root.status.durationMs))
        }
    }

    RowLayout {
        anchors.fill: parent
        spacing: 2
        visible: root.status.timeline === true

        IconButton {
            enabled: root.playable
            iconPath: "M1 1 H3 V11 H1 Z M11 1 L4 6 L11 11 Z"
            accessibleName: root.status.stepping ? qsTr("Item anterior ou recomeçar") : qsTr("Recomeçar")
            onActivated: App.media.previous(root.inputId)
        }
        IconButton {
            enabled: root.playable
            iconPath: root.status.playing ? "M2 1 H5 V11 H2 Z M7 1 H10 V11 H7 Z" : "M3 1 L11 6 L3 11 Z"
            accessibleName: root.status.playing ? qsTr("Pausar") : qsTr("Tocar")
            onActivated: App.media.playPause(root.inputId)
        }
        IconButton {
            enabled: root.playable
            iconPath: "M1 1 L8 6 L1 11 Z M9 1 H11 V11 H9 Z"
            accessibleName: root.status.stepping ? qsTr("Próximo item") : qsTr("Ir para o fim")
            onActivated: App.media.next(root.inputId)
        }
        // Vídeo: liga e desliga a repetição na mesma fonte (no ar, o vídeo segue de onde está;
        // vale também sob o preview, pois é configuração do input). Lista: só mostra o estado,
        // porque a repetição da sequência só muda ao refazer a fonte (pelas propriedades).
        IconButton {
            glyph: "↻"
            active: root.status.looping === true
            toggle: true
            enabled: root.status.loopable === true
            accessibleName: qsTr("Repetir")
            onActivated: App.media.toggleLoop(root.inputId)
        }

        TimeText {
            text: root.status.elapsedText ?? ""
        }
        Scrubber { Layout.fillWidth: true }
        TimeText {
            text: root.status.remainingText ?? ""
        }
        TimeText {
            visible: root.status.stepping === true && root.status.itemCount > 0
            text: qsTr("%1 / %2").arg(root.status.itemNumber).arg(root.status.itemCount)
            color: Theme.textTertiary
        }
    }

    RowLayout {
        anchors.centerIn: parent
        spacing: 8
        visible: root.steps

        // Reiniciar: volta à primeira página (Slides) ou à primeira tela (Hinário).
        IconButton {
            enabled: root.status.itemNumber > 1
            iconPath: "M1 1 H3 V11 H1 Z M11 1 L4 6 L11 11 Z"
            accessibleName: root.status.pluginSteps === true ? qsTr("Reiniciar (primeira tela)") : qsTr("Reiniciar (primeira página)")
            onActivated: App.media.first(root.inputId)
        }
        IconButton {
            iconPath: "M8 1 L9.5 2.5 L6 6 L9.5 9.5 L8 11 L3 6 Z"
            accessibleName: root.status.pluginSteps === true ? qsTr("Tela anterior") : qsTr("Página anterior")
            onActivated: App.media.previous(root.inputId)
        }
        Text {
            Layout.minimumWidth: 56
            horizontalAlignment: Text.AlignHCenter
            text: root.status.itemCount > 0 ? qsTr("%1 / %2").arg(root.status.itemNumber).arg(root.status.itemCount) : "–"
            color: Theme.text
            font.family: Theme.mono
            font.pixelSize: 12
            font.weight: Font.DemiBold
        }
        IconButton {
            iconPath: "M4 1 L2.5 2.5 L6 6 L2.5 9.5 L4 11 L9 6 Z"
            accessibleName: root.status.pluginSteps === true ? qsTr("Próxima tela") : qsTr("Próxima página")
            onActivated: App.media.next(root.inputId)
        }
    }
}

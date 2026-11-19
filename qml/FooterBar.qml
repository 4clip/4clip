import QtQuick
import QtQuick.Layouts

// Rodapé: input, configurações, gravar, transmitir, MultiCorder, tela cheia, overlays e FTB.
Rectangle {
    id: root

    signal addInputRequested()
    signal settingsRequested()
    // Parar no ar pede confirmação (quem abre o diálogo é a janela principal):
    // "recording", "streaming" ou "multiCorder".
    signal stopRequested(string output)

    implicitHeight: 60
    radius: Theme.radiusCard
    color: Theme.panel
    border.color: Theme.panelBorder

    RowLayout {
        anchors.fill: parent
        anchors.margins: 8
        spacing: 8

        TButton {
            text: qsTr("+  Input")
            fill: Theme.primary
            stroke: Theme.primary
            ink: Theme.textOnPrimary
            onClicked: root.addInputRequested()
        }

        TButton {
            text: qsTr("Ajustes")
            onClicked: root.settingsRequested()
            Accessible.name: qsTr("Configurações")
        }

        Rectangle { Layout.preferredWidth: 1; Layout.preferredHeight: 28; color: Theme.panelBorder }

        TButton {
            text: qsTr("●  Gravar")
            fill: App.output.recording ? Theme.dangerBg : Theme.button
            stroke: App.output.recording ? Theme.program : Theme.fieldBorder
            ink: App.output.recording ? Theme.dangerText : Theme.text
            subtitle: App.output.recording ? App.output.recordingTime : ""
            shortcutAction: "toggleRecording"
            onClicked: App.output.recording ? root.stopRequested("recording") : App.output.toggleRecording()
        }

        TButton {
            text: qsTr("●  Transmitir")
            fill: App.output.streaming ? Theme.dangerBg : Theme.button
            stroke: App.output.streaming ? Theme.program : Theme.fieldBorder
            ink: App.output.streaming ? Theme.dangerText : Theme.text
            subtitle: App.output.streaming ? App.output.streamingTime : ""
            shortcutAction: "toggleStreaming"
            onClicked: App.output.streaming ? root.stopRequested("streaming") : App.output.toggleStreaming()
        }

        // Cada input marcado em Ajustes › Gravação num arquivo próprio (ISO).
        TButton {
            text: qsTr("MultiCorder")
            fill: App.multiCorder.active ? Theme.dangerBg : Theme.button
            stroke: App.multiCorder.active ? Theme.program : Theme.fieldBorder
            ink: App.multiCorder.active ? Theme.dangerText : Theme.text
            subtitle: App.multiCorder.active ? App.multiCorder.time : ""
            shortcutAction: "toggleMultiCorder"
            Accessible.name: App.multiCorder.active ? qsTr("Parar o MultiCorder") : qsTr("Iniciar o MultiCorder")
            onClicked: App.multiCorder.active ? root.stopRequested("multiCorder") : App.multiCorder.start()
        }

        // Como o botão Fullscreen do vMix: program em tela cheia no segundo monitor. Aceso é o
        // pedido; a legenda diz o que está de fato na tela (status da saída do telão).
        TButton {
            id: fullscreenButton

            readonly property string status: App.externalOutputs.screenOutputStatus
            readonly property bool trouble: App.output.fullscreenOutput && !App.externalOutputs.screenOutputShowing

            function caption() {
                if (!App.output.fullscreenOutput)
                    return qsTr("Desligada")
                switch (status) {
                case "fullscreen": return qsTr("Monitor %1 · telão").arg(App.externalOutputs.screenOutputScreen)
                case "noSecondScreen": return qsTr("Janela (só 1 monitor)")
                case "window": return qsTr("Numa janela")
                default: return qsTr("Não está na tela")
                }
            }

            text: qsTr("Tela cheia")
            alignLeft: true
            leftPadding: 12
            subtitle: caption()
            fill: App.output.fullscreenOutput ? Theme.selected : Theme.button
            stroke: App.output.fullscreenOutput ? Theme.accent : Theme.fieldBorder
            subInk: trouble ? Theme.warning : App.output.fullscreenOutput ? Theme.accentText : Theme.textSecondary
            Accessible.name: App.output.fullscreenOutput ? qsTr("Desligar tela cheia no telão") : qsTr("Mostrar o program em tela cheia no telão")
            onClicked: App.output.toggleFullscreenOutput()
        }

        TButton {
            text: qsTr("Playlist")
            enabled: false // etapa 3
        }

        OutputHealthBar { Layout.fillWidth: true }

        Repeater {
            model: App.overlays.channels

            delegate: TButton {
                required property int index
                required property var modelData
                readonly property bool active: modelData >= 0
                readonly property var input: active ? App.inputs.get(modelData) : null

                Layout.preferredWidth: 110
                alignLeft: true
                leftPadding: 10
                rightPadding: 8
                textSize: 12
                text: qsTr("Overlay %1").arg(index + 1)
                subtitle: input ? input.name : qsTr("Vazio")
                fill: active ? Theme.selected : Theme.button
                stroke: active ? Theme.accent : Theme.fieldBorder
                subInk: active ? Theme.accentText : Theme.textTertiary
                Accessible.name: (active ? qsTr("Tirar overlay %1 do ar") : qsTr("Overlay %1 vazio")).arg(index + 1)
                shortcutAction: "overlayToggle"
                shortcutNumber: index + 1
                onClicked: App.overlays.clear(index)
            }
        }

        TButton {
            text: qsTr("FTB")
            font.letterSpacing: 0.8
            fill: App.switcher.fadeToBlack ? Theme.programLabel : Theme.button
            stroke: App.switcher.fadeToBlack ? Theme.program : Theme.fieldBorder
            ink: App.switcher.fadeToBlack ? Theme.textOnPrimary : Theme.strongText
            Accessible.name: App.switcher.fadeToBlack ? qsTr("Voltar a imagem") : qsTr("Fade to black")
            shortcutAction: "fadeToBlack"
            onClicked: App.switcher.toggleFadeToBlack()
        }
    }
}

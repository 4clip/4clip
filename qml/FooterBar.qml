import QtQuick
import QtQuick.Layouts

// Rodapé: input, configurações, gravar, transmitir, MultiCorder, tela cheia, overlays e FTB.
Rectangle {
    id: root

    signal addInputRequested()
    signal settingsRequested()
    // Configurações › Saídas, pelo menu da tela cheia.
    signal outputsSettingsRequested()
    // Parar no ar pede confirmação (quem abre o diálogo é a janela principal):
    // "recording", "streaming" ou "multiCorder".
    signal stopRequested(string output)

    // Modo treino (tour): as saídas recusam ligar no C++; aqui os botões ficam desligados e o
    // motivo vai para o leitor de tela (o passo 8 do tour o explica). Como legenda, ele alargava
    // Gravar e Transmitir e cortava o relógio do rodapé.
    readonly property bool training: App.training.active
    readonly property string trainingNote: qsTr("Desligado no modo treino")

    implicitHeight: 60
    radius: Theme.radiusCard
    color: Theme.panel
    border.color: Theme.panelBorder

    RowLayout {
        anchors.fill: parent
        anchors.margins: 8
        spacing: 8

        TButton {
            id: addButton
            text: qsTr("+  Input")
            fill: Theme.primary
            stroke: Theme.primary
            ink: Theme.textOnPrimary
            onClicked: root.addInputRequested()
        }

        TButton {
            text: qsTr("Configurações")
            onClicked: root.settingsRequested()
        }

        Rectangle { Layout.preferredWidth: 1; Layout.preferredHeight: 28; color: Theme.panelBorder }

        TButton {
            id: recordButton
            text: qsTr("●  Gravar")
            enabled: !root.training || App.output.recording
            fill: App.output.recording ? Theme.dangerBg : Theme.button
            stroke: App.output.recording ? Theme.program : Theme.fieldBorder
            ink: App.output.recording ? Theme.dangerText : Theme.text
            subtitle: App.output.recording ? App.output.recordingTime : ""
            Accessible.description: root.training ? root.trainingNote : ""
            shortcutAction: "toggleRecording"
            onClicked: App.output.recording ? root.stopRequested("recording") : App.output.toggleRecording()
        }

        TButton {
            id: streamButton
            text: qsTr("●  Transmitir")
            enabled: !root.training || App.output.streaming
            fill: App.output.streaming ? Theme.dangerBg : Theme.button
            stroke: App.output.streaming ? Theme.program : Theme.fieldBorder
            ink: App.output.streaming ? Theme.dangerText : Theme.text
            subtitle: App.output.streaming ? App.output.streamingTime : ""
            Accessible.description: root.training ? root.trainingNote : ""
            shortcutAction: "toggleStreaming"
            onClicked: App.output.streaming ? root.stopRequested("streaming") : App.output.toggleStreaming()
        }

        // Cada input marcado em Configurações › Gravação num arquivo próprio (ISO).
        TButton {
            text: qsTr("MultiCorder")
            enabled: !root.training || App.multiCorder.active
            fill: App.multiCorder.active ? Theme.dangerBg : Theme.button
            stroke: App.multiCorder.active ? Theme.program : Theme.fieldBorder
            ink: App.multiCorder.active ? Theme.dangerText : Theme.text
            subtitle: App.multiCorder.active ? App.multiCorder.time : ""
            Accessible.description: root.training ? root.trainingNote : ""
            shortcutAction: "toggleMultiCorder"
            Accessible.name: App.multiCorder.active ? qsTr("Parar o MultiCorder") : qsTr("Iniciar o MultiCorder")
            onClicked: App.multiCorder.active ? root.stopRequested("multiCorder") : App.multiCorder.start()
        }

        // Como o botão Fullscreen do vMix: program em tela cheia no segundo monitor. Aceso é o
        // pedido; a legenda diz o que está de fato na tela (status da saída do telão). O ▾ ao
        // lado escolhe a tela (monitor, automático ou janela).
        RowLayout {
        spacing: 2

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
            // Modo treino: desligada (o motivo aparece em Gravar e Transmitir).
            enabled: !root.training || App.output.fullscreenOutput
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
            implicitWidth: 32
            leftPadding: 0
            rightPadding: 0
            text: "▾"
            enabled: fullscreenButton.enabled
            fill: App.output.fullscreenOutput ? Theme.selected : Theme.button
            stroke: App.output.fullscreenOutput ? Theme.accent : Theme.fieldBorder
            Accessible.name: qsTr("Escolher a tela da tela cheia")
            onClicked: screenMenu.visible ? screenMenu.close() : screenMenu.open()

            ScreenOutputMenu {
                id: screenMenu
                y: -height - 8
                onSettingsRequested: root.outputsSettingsRequested()
            }
        }
        }

        // Playlist: o botão só mostra ou esconde a faixa acima do rodapé (nunca põe nada no ar).
        // Tocando, diz o que está no ar e o que vem; o pedaço colado para ou retoma.
        RowLayout {
            spacing: 2

            TButton {
                id: playlistButton
                text: App.workspace.playlistDock === "hidden" ? qsTr("Playlist ▴") : qsTr("Playlist ▾")
                alignLeft: true
                leftPadding: 12
                subtitle: !App.playlist.running ? (App.playlist.count > 0 ? qsTr("%n item(ns)", "", App.playlist.count) : "")
                          : App.playlist.paused ? qsTr("Pausada · Retomar")
                          : App.playlist.currentName.length > 0
                            ? qsTr("▶ %1 · %2").arg(App.playlist.currentName).arg(App.playlist.remainingText)
                            : qsTr("Próximo em %1").arg(App.playlist.remainingText)
                fill: App.playlist.paused ? Theme.warningBg : App.playlist.running ? Theme.selected : Theme.button
                stroke: App.playlist.paused ? Theme.warning : App.playlist.running ? Theme.accent : Theme.fieldBorder
                subInk: App.playlist.paused ? Theme.warningText : Theme.accentText
                Accessible.name: App.workspace.playlistDock === "hidden" ? qsTr("Mostrar a faixa da Playlist")
                                                                        : qsTr("Esconder a faixa da Playlist")
                onClicked: App.workspace.togglePlaylistDock()
            }
            TButton {
                visible: App.playlist.running
                implicitWidth: 36
                leftPadding: 0
                rightPadding: 0
                text: App.playlist.paused ? "▶" : "■"
                fill: App.playlist.paused ? Theme.warningBg : Theme.selected
                stroke: App.playlist.paused ? Theme.warning : Theme.accent
                Accessible.name: App.playlist.paused ? qsTr("Retomar a Playlist") : qsTr("Parar a Playlist")
                onClicked: App.playlist.paused ? App.playlist.resume() : App.playlist.stop()
            }
        }

        OutputHealthBar { Layout.fillWidth: true }

        Repeater {
            model: App.overlays.channels

            delegate: TButton {
                required property int index
                required property var modelData
                readonly property bool active: modelData >= 0
                readonly property var input: active ? App.inputs.get(modelData) : null

                // Compactos: cabe "Overlay 1" e o começo do nome do input. Na janela mínima
                // (1280 px) cedem mais um pouco para o FTB não sair do rodapé.
                Layout.fillWidth: true
                Layout.minimumWidth: 68
                Layout.preferredWidth: 80
                Layout.maximumWidth: 80
                alignLeft: true
                leftPadding: 8
                rightPadding: 6
                textSize: 11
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

    TourTarget { name: "addInput"; item: addButton }
    TourTarget { name: "outputs"; item: recordButton; through: streamButton }
    // Sem passo: o TourOverlay usa para pôr a faixa do modo treino fora do caminho.
    TourTarget { name: "footerBar"; item: root }
}

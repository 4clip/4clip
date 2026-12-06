import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

// Tela principal, fiel a design/mockup/Main.dc.html.
ApplicationWindow {
    id: window

    width: 1600
    height: 1000
    minimumWidth: 1280
    // Cabe num notebook de 1366 × 768 com a barra de tarefas do Windows e a barra de título.
    minimumHeight: 620
    visible: true
    title: qsTr("4clip — %1").arg(App.projectName)
    color: Theme.window
    font.family: Theme.sans

    // Menu do sistema: barra na janela no Windows e no Linux. No macOS fica vazio (a barra do
    // sistema vem do SystemMenu), senão o MenuBar do QtQuick.Controls iria para a barra nativa.
    menuBar: Loader {
        active: Qt.platform.os !== "osx"
        sourceComponent: AppMenuBar {}
    }

    // Fechar a janela (ou Cmd+Q, que passa por aqui) com gravação, transmissão ou saída externa
    // no ar pergunta antes; a regra fica em App.preferences (Configurações › Geral).
    onClosing: close => {
        if (!App.preferences.closeNeedsConfirmation)
            return
        close.accepted = false
        confirmClose.open()
    }

    // Conteúdo e, à direita, o trilho do assistente (quando ligado em Configurações › Assistente).
    RowLayout {
        anchors.fill: parent
        anchors.margins: 8
        spacing: 8

        ColumnLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            spacing: 8

            TopBar {
                Layout.fillWidth: true
                onPresetsRequested: presetsHome.open()
                onSavePresetRequested: saveDialog.openForCurrent()
                onAboutRequested: AppMenu.showAbout()
            }

            StatusBanners {
                Layout.fillWidth: true
                onLicenseDetailsRequested: settings.openAt("assinatura")
            }

            // Monitores + mixer em cima, grade de inputs embaixo. As divisões se arrastam; dois
            // cliques numa divisão voltam ao automático. Os tamanhos ficam no preset (App.workspace).
            SplitView {
                id: verticalSplit
                Layout.fillWidth: true
                Layout.fillHeight: true
                orientation: Qt.Vertical
                handle: SplitHandleBar { vertical: false }

                readonly property real available: height - 8
                property real sizeAtPress: 0

                function applyTop() {
                    if (!resizing)
                        topRow.SplitView.preferredHeight = App.workspace.topHeight(available, monitorsArea.wantedHeight)
                }

                onAvailableChanged: applyTop()
                // Soltar: o controlador decide se foi arraste (grava), clique ou duplo clique (volta ao
                // automático). Depois a tela segue o valor guardado (que pode ter sido limitado).
                onResizingChanged: {
                    if (resizing) {
                        sizeAtPress = topRow.height
                        return
                    }
                    App.workspace.topReleased(sizeAtPress, topRow.height, available, Date.now(),
                                              Qt.styleHints.mouseDoubleClickInterval)
                    applyTop()
                }
                Component.onCompleted: applyTop()

                SplitView {
                    id: topRow
                    orientation: Qt.Horizontal
                    // Cabe a coluna das transições (Quick Play, CUT, transições e a T-bar).
                    SplitView.minimumHeight: monitorsArea.minimumHeight
                    handle: SplitHandleBar { vertical: true }

                    // Com faixas de input à vista, o mixer pede mais 40 px (Master, ~2 canais e ~2 inputs).
                    readonly property real autoMixerWidth: App.inputAudio.stripFilter !== 2 ? 340 : 300
                    property real sizeAtPress: 0

                    function applyMixer() {
                        if (!resizing)
                            mixer.SplitView.preferredWidth = App.workspace.mixerWidth(width, autoMixerWidth)
                    }

                    onWidthChanged: applyMixer()
                    onResizingChanged: {
                        if (resizing) {
                            sizeAtPress = mixer.width
                            return
                        }
                        App.workspace.mixerReleased(sizeAtPress, mixer.width, width, Date.now(),
                                                    Qt.styleHints.mouseDoubleClickInterval)
                        applyMixer()
                    }
                    Component.onCompleted: applyMixer()

                    MonitorsArea {
                        id: monitorsArea
                        SplitView.fillWidth: true
                        SplitView.minimumWidth: 640
                        onWantedHeightChanged: verticalSplit.applyTop()
                        onTransitionSettingsRequested: settings.openAt("transicoes")
                    }

                    AudioMixer {
                        id: mixer
                        SplitView.minimumWidth: 200
                        onPropertiesRequested: inputId => properties.openFor(inputId, "audio")
                    }
                }

                InputsPanel {
                    id: inputsPanel
                    SplitView.fillHeight: true
                    // Uma fileira de cartões compactos com os botões à vista (InputGrid).
                    SplitView.minimumHeight: inputsPanel.minimumHeight
                    onAddInputRequested: group => addDialog.openForNew(group)
                    onPropertiesRequested: id => properties.openFor(id)
                    onManageTabsRequested: groupKey => settings.openTabs(groupKey)
                }

                Connections {
                    target: App.workspace
                    function onChanged() {
                        verticalSplit.applyTop()
                        topRow.applyMixer()
                    }
                }
            }

            PlaylistDock {
                Layout.fillWidth: true
                Layout.preferredHeight: implicitHeight
                // Aberta, a faixa não pode tirar da grade o mínimo dela nem dos monitores. A conta
                // usa só o que não depende da faixa (topo da divisão e altura do rodapé).
                roomForOpen: window.height - verticalSplit.y - footerBar.height - openHeight
                             >= monitorsArea.minimumHeight + inputsPanel.SplitView.minimumHeight + 64
            }

            FooterBar {
                id: footerBar
                Layout.fillWidth: true
                onAddInputRequested: addDialog.openForNew(App.currentUserGroup)
                onSettingsRequested: settings.openAt("")
                onOutputsSettingsRequested: settings.openAt("saidas")
                onStopRequested: output => stops.ask(output)
            }
        }

        AssistantRail {
            Layout.fillHeight: true
            visible: App.assistantSettings.enabled
            chatOpen: assistantWindow.visible
            onToggled: assistantWindow.visible = !assistantWindow.visible
        }
    }

    AssistantWindow {
        id: assistantWindow
        hostWindow: window
        visible: false
        onSettingsRequested: settings.openAt("assistente")
    }
    // Desligar o assistente nas configurações fecha o chat.
    Connections {
        target: App.assistantSettings
        function onEnabledChanged() {
            if (!App.assistantSettings.enabled)
                assistantWindow.close()
        }
    }

    // Saídas externas em monitores e janelas (telão, multiview): uma janela por saída.
    // O Instantiator não dá transientParent às janelas que cria: sem ele, uma saída aberta
    // conta como janela principal e fechar a janela do 4clip não fecha o app (o telão fica
    // no ar sem controle).
    Instantiator {
        model: App.externalOutputs.outputs
        delegate: OutputWindow {
            transientParent: window
        }
    }

    AddInputDialog { id: addDialog }

    PluginWindows { hostWindow: window }

    PropertiesPanel { id: properties }

    PresetsHome { id: presetsHome }

    StopConfirmations {
        id: stops
        anchors.fill: parent
    }

    ConfirmDialog {
        id: confirmClose
        title: qsTr("Fechar o 4clip?")
        message: qsTr("Há gravação, transmissão ou saída externa no ar. Fechar o 4clip encerra tudo agora.")
        cancelText: qsTr("Continuar no ar")
        confirmText: qsTr("Fechar o 4clip")
        onConfirmed: {
            App.preferences.allowClose()
            window.close()
        }
    }
    // A gravação parou (atalho, API, disco cheio) ou a saída foi desligada com a pergunta aberta:
    // ela não vale mais. O 4clip continua aberto; fechar de novo fecha direto.
    Connections {
        target: App.preferences
        function onCloseNeedsConfirmationChanged() {
            if (!App.preferences.closeNeedsConfirmation && confirmClose.opened)
                confirmClose.close()
        }
    }

    ShortcutsSheet {
        id: shortcutsSheet
        onEditRequested: settings.openAt("atalhos")
    }

    // Atalhos de teclado (App.shortcuts): com diálogo aberto eles não disparam; parar gravação
    // ou transmissão pelo atalho passa pelas mesmas confirmações dos botões.
    Binding {
        target: App.shortcuts
        property: "suspended"
        value: ModalState.active
    }
    Connections {
        target: App.shortcuts
        function onCheatSheetRequested() { shortcutsSheet.open() }
        function onStopConfirmationRequested(output: string) { stops.ask(output) }
    }

    PresetSaveDialog { id: saveDialog }
    PresetLinkConnections { appWindow: window; presetsScreen: presetsHome }
    SystemMenu { appWindow: window; settingsDialog: settings; shortcutsDialog: shortcutsSheet }

    PresetShortcuts { dialog: saveDialog; presetsScreen: presetsHome }

    SettingsDialog {
        id: settings
        onPresetsRequested: presetsHome.open()
    }

    // Assinatura vencida ou sem conta, só na abertura: cobre tudo até a licença chegar.
    LicenseGateScreen {}
    // Boas-vindas e tour do primeiro evento: véu e cartão por cima da tela.
    OnboardingLayer {
        id: onboarding
        anchors.fill: parent
        z: 10
        presetsScreen: presetsHome
        settingsDialog: settings
    }

    // Desenvolvimento: abrir um diálogo direto, para capturas e conferência com o mockup.
    //   --open=add-input[:Tipo]   --open=settings[:pagina]   --open=properties:<id do input>[:aba]
    //   --open=presets   --open=save-preset   --open=main (só a janela, sem a tela de presets)
    //   --open=template:<chave> (preset novo do modelo; tratado pelo próprio PresetsHome)
    //   --open=confirm-stop[:recording|streaming|multiCorder] (confirmação de parar)   --open=multicorder (liga o MultiCorder)   --open=confirm-close (fechar com algo no ar)   --open=about (Sobre o 4clip)   --open=shortcuts (cola dos atalhos)   --open=group:<chave da aba>   --open=rundown
    //   --open=playlist (faixa da Playlist aberta)   --open=playlist-demo (com os inputs 4 a 7 tocando; os dois tratados pelo PlaylistDock)
    //   --open=transicoes:<1-4> (Configurações › Transições com esse botão em edição)
    //   --open=webhook-new (Configurações › Webhooks com o diálogo Novo webhook)
    //   --open=plugin-store[:<id>] (Configurações › Plugins na aba Loja, ou na página do plugin)
    //   --open=plugin-install:<arquivo .4clipplugin> (o diálogo de instalar com a prévia do pacote)
    //   --open=webhook-edit:<id> (o mesmo, com o diálogo Editar do webhook)
    //   --open=api-token:<nome> (cria um token extra da API)   --open=api-pairing (gera um código de pareamento)
    //   --open=save-preset:pack (Salvar preset com "Empacotar mídias junto" ligado)
    //   --open=presets-locate:<arquivo faltando>|<arquivo novo> (tela de presets depois do
    //   "Localizar…" no preset escolhido, sem o seletor de arquivo)
    //   --open=welcome[:1-5] (boas-vindas no slide)   --open=tour[:1-9] (tour no preset de treino, no passo)
    //   --open=assistant (chat do assistente aberto; o trilho só aparece com o assistente ligado)
    // Sem --open: as boas-vindas (se App.onboarding pedir) e, sem preset aberto, a tela de presets.
    //   (Tipo = nome do enum InputKind, ex.: --open=add-input:List; --open=add-input:Image:<arquivo>
    //   ou --open=add-input:Title:<texto> já preenchem a fonte, para capturar a prévia)
    Component.onCompleted: {
        const opens = Qt.application.arguments.filter(argument => argument.startsWith("--open="))
        if (opens.length === 0)
            onboarding.showAtStartup()
        for (const argument of opens) {
            if (onboarding.openForCapture(argument))
                continue
            if (argument.startsWith("--open=add-input")) {
                addDialog.openForNew(App.currentUserGroup)
                const kind = argument.split(":")[1]
                if (kind !== undefined && InputKind[kind] !== undefined)
                    addDialog.chooseKind(InputKind[kind])
                const value = argument.split(":").slice(2).join(":") // arquivo ou texto (capturas)
                if (value.length > 0)
                    addDialog.prefill(value)
            }
            else if (argument.startsWith("--open=plugin-action:"))
                App.plugins.run(argument.substring("--open=plugin-action:".length), -1)
            else if (argument.startsWith("--open=add-plugin:")) {
                // --open=add-plugin:<plugin>:<tipo>[:chave=valor,...] (capturas e testes manuais; o
                // estado já escolhido no formulário, ex.: firstHymn=15, para capturar a prévia)
                addDialog.openForNew(App.currentUserGroup)
                addDialog.choosePluginForCapture(argument.substring("--open=add-plugin:".length))
            }
            else if (argument === "--open=webhook-new")
                settings.openWebhookNew()
            else if (argument.startsWith("--open=webhook-edit:"))
                settings.openWebhookEdit(argument.split(":")[1])
            else if (argument.startsWith("--open=plugin-store"))
                settings.openPluginStore(argument.split(":")[1] ?? "")
            else if (argument.startsWith("--open=plugin-install:"))
                settings.openPluginInstall(Qt.url("file://" + argument.substring("--open=plugin-install:".length)))
            else if (argument.startsWith("--open=transicoes:"))
                settings.openTransitions(parseInt(argument.split(":")[1]) - 1) // botão 1–4 em edição
            else if (argument === "--open=settings:abas")
                settings.openTabs(App.currentUserGroup) // o mesmo caminho do duplo clique numa aba
            else if (argument === "--open=api-pairing")
                App.api.pairing.generate() // código de pareamento na tela (use com --open=settings:api)
            else if (argument.startsWith("--open=api-token:"))
                App.api.tokens.create(argument.substring("--open=api-token:".length)) // token extra (capturas)
            else if (argument.startsWith("--open=settings"))
                settings.openAt(argument.split(":")[1])
            else if (argument === "--open=presets")
                presetsHome.open()
            else if (argument === "--open=save-preset")
                saveDialog.openForCurrent()
            else if (argument === "--open=save-preset:pack") {
                saveDialog.openForCurrent()
                saveDialog.pack = true
            }
            else if (argument.startsWith("--open=presets-locate:")) {
                const files = argument.substring("--open=presets-locate:".length).split("|")
                presetsHome.open()
                presetsHome.locate(files[0], Qt.resolvedUrl("file://" + files[1]))
            }
            else if (argument === "--open=rundown")
                inputsPanel.view = "rundown"
            else if (argument.startsWith("--open=group:"))
                App.currentGroup = argument.substring("--open=group:".length) // aba inteligente: "smart:cameras"
            else if (argument.startsWith("--open=confirm-stop"))
                stops.ask(argument.split(":")[1] || "recording")
            else if (argument === "--open=performance-test")
                App.performanceTest.start() // teste de desempenho rodando (use com --open=settings:video)
            else if (argument === "--open=multicorder")
                App.multiCorder.start() // botão MultiCorder do rodapé ligado, para capturas
            else if (argument === "--open=confirm-close")
                confirmClose.open()
            else if (argument === "--open=shortcuts")
                shortcutsSheet.open()
            else if (argument === "--open=about")
                AppMenu.showAbout()
            else if (argument === "--open=assistant")
                assistantWindow.visible = true // chat do assistente aberto (capturas)
            else if (argument.startsWith("--open=properties:"))
                properties.openFor(parseInt(argument.split(":")[1]), argument.split(":")[2])
        }
    }
}

import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

// Tela principal, fiel a design/mockup/Main.dc.html.
ApplicationWindow {
    id: window

    width: 1600
    height: 1000
    minimumWidth: 1280
    minimumHeight: 780
    visible: true
    title: qsTr("Take — %1").arg(App.projectName)
    color: Theme.window
    font.family: Theme.sans

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 8
        spacing: 8

        TopBar {
            Layout.fillWidth: true
            onPresetsRequested: presetsHome.open()
            onSavePresetRequested: saveDialog.openForCurrent()
            onAboutRequested: aboutDialog.open()
        }

        ErrorBanner {
            Layout.fillWidth: true
        }

        // Linha de monitores + mixer: altura fixa pelos monitores. Sem o fillHeight: false,
        // o fillHeight do mixer "sobe" para esta linha e ela rouba a altura da grade de inputs.
        RowLayout {
            Layout.fillWidth: true
            Layout.fillHeight: false
            spacing: 8

            Rectangle {
                Layout.fillWidth: true
                Layout.preferredHeight: monitors.implicitHeight + 24
                radius: Theme.radiusCard
                color: Theme.panel
                border.color: Theme.panelBorder

                RowLayout {
                    id: monitors
                    x: 12
                    y: 12
                    width: parent.width - 24
                    spacing: 12

                    readonly property int transitionWidth: 140
                    readonly property real monitorWidth: Math.max(240, Math.floor((width - transitionWidth - spacing * 2) / 2))

                    MonitorPanel {
                        Layout.preferredWidth: monitors.monitorWidth
                        frameWidth: monitors.monitorWidth
                        Layout.alignment: Qt.AlignTop
                        label: qsTr("PREVIEW")
                        tone: Theme.preview
                        title: App.inputs.label(App.switcher.previewId) || qsTr("Nenhum input")
                        caption: App.inputs.get(App.switcher.previewId).detail || ""
                        footer: PreviewBar { Layout.fillWidth: true }

                        VideoView {
                            anchors.fill: parent
                            inputId: App.switcher.previewId
                        }

                        // Vídeo real (libobs): miniatura enquanto não há janela nativa, depois a janela.
                        // Os dois ficam inertes no motor simulado e o placeholder acima aparece.
                        ThumbnailView {
                            anchors.fill: parent
                            visible: !previewSurface.active
                            host: App.thumbnails
                            target: VideoTarget.Preview
                        }

                        VideoSurface {
                            id: previewSurface
                            anchors.fill: parent
                            host: App.displays
                            target: VideoTarget.Preview
                            // Janela nativa fica por cima de diálogos: some enquanto houver um aberto.
                            suspended: ModalState.active
                        }
                    }

                    TransitionPanel {
                        Layout.preferredWidth: monitors.transitionWidth
                        Layout.fillHeight: true
                    }

                    MonitorPanel {
                        Layout.preferredWidth: monitors.monitorWidth
                        frameWidth: monitors.monitorWidth
                        Layout.alignment: Qt.AlignTop
                        label: qsTr("PROGRAM")
                        tone: Theme.program
                        badge: App.output.fullscreenOutput ? qsTr("NO TELÃO") : ""
                        title: App.inputs.label(App.switcher.programId) || qsTr("Nenhum input")
                        caption: App.inputs.get(App.switcher.programId).detail || ""
                        footer: ProgramBar { Layout.fillWidth: true }

                        ProgramComposite {
                            anchors.fill: parent
                        }

                        ThumbnailView {
                            anchors.fill: parent
                            visible: !programSurface.active
                            host: App.thumbnails
                            target: VideoTarget.Program
                        }

                        VideoSurface {
                            id: programSurface
                            anchors.fill: parent
                            host: App.displays
                            target: VideoTarget.Program
                            suspended: ModalState.active
                        }
                    }
                }
            }

            AudioMixer {
                Layout.preferredWidth: 300
                Layout.fillHeight: true
            }
        }

        InputsPanel {
            id: inputsPanel
            Layout.fillWidth: true
            Layout.fillHeight: true
            onAddInputRequested: group => addDialog.openForNew(group)
            onPropertiesRequested: id => properties.openFor(id)
            onManageTabsRequested: groupKey => settings.openTabs(groupKey)
        }

        FooterBar {
            Layout.fillWidth: true
            onAddInputRequested: addDialog.openForNew(App.currentGroup)
            onSettingsRequested: settings.openAt("")
            onStopRecordingRequested: confirmStopRecording.open()
            onStopStreamingRequested: confirmStopStreaming.open()
        }
    }

    ProgramOutputWindow {}

    AddInputDialog { id: addDialog }

    PropertiesPanel { id: properties }

    PresetsHome { id: presetsHome }

    ConfirmDialog {
        id: confirmStopRecording
        title: qsTr("Parar a gravação?")
        message: qsTr("A gravação está em %1. Parar agora fecha o arquivo; uma nova gravação começa outro arquivo.")
                 .arg(App.output.recordingTime)
        cancelText: qsTr("Continuar gravando")
        confirmText: qsTr("Parar a gravação")
        onConfirmed: if (App.output.recording) App.output.toggleRecording()
    }

    ConfirmDialog {
        id: confirmStopStreaming
        title: qsTr("Encerrar a transmissão?")
        message: qsTr("Vocês estão ao vivo há %1. Encerrar desliga a transmissão em todos os destinos.")
                 .arg(App.output.streamingTime)
        cancelText: qsTr("Continuar ao vivo")
        confirmText: qsTr("Encerrar transmissão")
        onConfirmed: if (App.output.streaming) App.output.toggleStreaming()
    }

    PresetSaveDialog { id: saveDialog }
    AboutDialog { id: aboutDialog }

    // Cmd+S salva no arquivo do preset; sem arquivo ainda, abre "Salvar preset".
    Shortcut {
        sequences: [StandardKey.Save]
        onActivated: if (!App.presets.save()) saveDialog.openForCurrent()
    }
    Shortcut {
        sequences: [StandardKey.Open]
        onActivated: presetsHome.open()
    }

    SettingsDialog {
        id: settings
        onPresetsRequested: presetsHome.open()
    }

    // Desenvolvimento: abrir um diálogo direto, para capturas e conferência com o mockup.
    //   --open=add-input[:Tipo]   --open=settings[:pagina]   --open=properties:<id do input>[:aba]
    //   --open=presets   --open=save-preset   --open=main (só a janela, sem a tela de presets)
    //   --open=confirm-stop (confirmação de parar a gravação)   --open=about (Sobre o Take)   --open=group:<chave da aba>   --open=rundown
    // Sem --open e sem preset aberto ao iniciar, a tela de presets aparece.
    //   (Tipo = nome do enum InputKind, ex.: --open=add-input:List)
    Component.onCompleted: {
        const opens = Qt.application.arguments.filter(argument => argument.startsWith("--open="))
        if (opens.length === 0 && App.presets.currentPath.length === 0)
            presetsHome.open()
        for (const argument of opens) {
            if (argument.startsWith("--open=add-input")) {
                addDialog.openForNew(App.currentGroup)
                const kind = argument.split(":")[1]
                if (kind !== undefined && InputKind[kind] !== undefined)
                    addDialog.chooseKind(InputKind[kind])
            }
            else if (argument === "--open=settings:abas")
                settings.openTabs(App.currentGroup) // o mesmo caminho do duplo clique numa aba
            else if (argument.startsWith("--open=settings"))
                settings.openAt(argument.split(":")[1])
            else if (argument === "--open=presets")
                presetsHome.open()
            else if (argument === "--open=save-preset")
                saveDialog.openForCurrent()
            else if (argument === "--open=rundown")
                inputsPanel.view = "rundown"
            else if (argument.startsWith("--open=group:"))
                App.currentGroup = argument.split(":")[1]
            else if (argument === "--open=confirm-stop")
                confirmStopRecording.open()
            else if (argument === "--open=about")
                aboutDialog.open()
            else if (argument.startsWith("--open=properties:"))
                properties.openFor(parseInt(argument.split(":")[1]), argument.split(":")[2])
        }
    }
}

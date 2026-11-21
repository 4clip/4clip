import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import "CaptureOpen.js" as CaptureOpen

// Diálogo "Adicionar input" (casca A do design/STYLE.md): tipos à esquerda, formulário
// do tipo no meio, prévia e opções comuns à direita, ação principal no canto de baixo.
Popup {
    id: dialog

    property string initialGroup: ""

    modal: true
    dim: true
    padding: 0
    anchors.centerIn: Overlay.overlay
    width: Math.min(1120, (parent ? parent.width : 1120) - 48)
    height: Math.min(760, (parent ? parent.height : 760) - 48)
    closePolicy: Popup.CloseOnEscape

    // Abre já no tipo Câmera, na aba que estava aberta na grade.
    function openForNew(group) {
        initialGroup = group || ""
        chooseKind(InputKind.Camera)
        open()
    }

    function chooseKind(kind) {
        const draft = App.inputLibrary.newDraft(kind)
        draft.groups = initialGroup.length > 0 ? [initialGroup] : []
        draft.toPreview = true
        editing.draft = draft
    }

    function choosePluginType(plugin, typeId) {
        const draft = App.plugins.newDraft(plugin, typeId)
        draft.groups = initialGroup.length > 0 ? [initialGroup] : []
        draft.toPreview = true
        editing.draft = draft
    }

    // Desenvolvimento (capturas, --open=add-input:Tipo:valor): a fonte do rascunho já escolhida,
    // como se o operador tivesse escolhido o arquivo ou digitado o texto do título.
    function prefill(value) {
        if (editing.kind === InputKind.Title) {
            editing.set("slideText", value)
            return
        }
        if (editing.kind === InputKind.Browser) {
            editing.setSetting("url", value)
            return
        }
        if (editing.kind === InputKind.Stream) { // como colar na aba de URL
            editing.set("settings", StreamUrls.withPastedUrl(editing.value("settings", {}), value))
            return
        }
        editing.setSetting("file", value)
        editing.set("sourceLabel", editing.fileName(value))
    }

    // Desenvolvimento (capturas, --open=add-plugin:...; o texto é lido pelo CaptureOpen.js): o tipo
    // do plugin escolhido e o estado do formulário já preenchido.
    function choosePluginForCapture(spec) {
        const draft = CaptureOpen.pluginDraft(spec)
        choosePluginType(draft.plugin, draft.type)
        editing.setSetting("state", Object.assign({}, editing.setting("state", {}), draft.state))
    }

    // A prévia sai antes: a câmera ou a porta do SRT do rascunho fica livre para o input novo (o
    // motor espera a fonte da prévia fechar antes de abrir a do input). Antes de tudo, o campo
    // com foco entrega o texto (o CSS do Navegador vale ao sair do campo, e o botão não tira o
    // foco ao ser clicado).
    function addInput() {
        dialog.contentItem.forceActiveFocus()
        App.draftPreview.clear()
        const id = App.inputLibrary.add(editing.draft)
        if (id < 0) {
            App.draftPreview.show(editing.draft)
            return
        }
        if (editing.value("toPreview", true))
            App.switcher.selectPreview(id)
        close()
    }

    InputDraftState { id: editing }
    ModalTracker { watched: dialog }

    // Prévia ao vivo: o rascunho vai ao motor (com debounce no C++) só com o diálogo aberto;
    // fechar, cancelar ou adicionar solta a fonte temporária (a câmera desliga).
    onOpened: App.draftPreview.show(editing.draft)
    onClosed: App.draftPreview.clear()
    Connections {
        target: editing
        enabled: dialog.visible
        function onDraftChanged() { App.draftPreview.show(editing.draft) }
    }

    Overlay.modal: Rectangle { color: Theme.scrim }

    background: Rectangle {
        radius: Theme.radiusWindow
        color: Theme.panel
        border.color: Theme.panelBorder
    }

    contentItem: ColumnLayout {
        spacing: 0

        // Título
        RowLayout {
            Layout.fillWidth: true
            Layout.preferredHeight: 60
            Layout.leftMargin: 20
            Layout.rightMargin: 12
            spacing: 12

            Column {
                Layout.fillWidth: true
                Text {
                    text: qsTr("Adicionar input")
                    color: Theme.text
                    font.family: Theme.sans
                    font.pixelSize: 17
                    font.weight: Font.DemiBold
                }
                Text {
                    text: editing.kind >= 0 ? inputForm.info.name || "" : ""
                    color: Theme.textSecondary
                    font.family: Theme.sans
                    font.pixelSize: 12
                }
            }
            TButton {
                implicitWidth: 36
                implicitHeight: 36
                leftPadding: 0
                rightPadding: 0
                text: "×"
                textSize: 18
                Accessible.name: qsTr("Fechar")
                onClicked: dialog.close()
            }
        }

        Rectangle { Layout.fillWidth: true; Layout.preferredHeight: 1; color: Theme.panelBorder }

        RowLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            spacing: 0

            InputKindRail {
                Layout.preferredWidth: 220
                Layout.fillHeight: true
                currentKind: editing.kind
                currentPlugin: (editing.draft.settings || {}).plugin || ""
                currentType: (editing.draft.settings || {}).type || ""
                onKindChosen: kind => dialog.chooseKind(kind)
                onPluginTypeChosen: (plugin, typeId) => dialog.choosePluginType(plugin, typeId)
            }

            Rectangle { Layout.preferredWidth: 1; Layout.fillHeight: true; color: Theme.panelBorder }

            Flickable {
                Layout.fillWidth: true
                Layout.fillHeight: true
                contentHeight: inputForm.implicitHeight + 40
                clip: true
                boundsBehavior: Flickable.StopAtBounds
                ScrollBar.vertical: ScrollBar {}

                InputForm {
                    id: inputForm
                    x: 20
                    y: 20
                    width: parent.width - 40
                    form: editing
                }
            }

            Rectangle { Layout.preferredWidth: 1; Layout.fillHeight: true; color: Theme.panelBorder }

            // Prévia e opções comuns a todos os tipos. Largura fixa: sem o fillWidth: false, o
            // fillWidth dos campos "sobe" para a coluna e ela toma o lugar do formulário.
            ColumnLayout {
                Layout.fillWidth: false
                Layout.preferredWidth: 300
                Layout.maximumWidth: 300
                Layout.fillHeight: true
                Layout.margins: 16
                spacing: 16

                DraftPreview {
                    Layout.fillWidth: true
                    tag: editing.kind === InputKind.Browser && editing.setting("transparent", true) ? qsTr("SEM FUNDO") : ""
                    plugin: editing.kind === InputKind.Plugin
                }

                BrowserPreviewInfo {
                    visible: editing.kind === InputKind.Browser
                    Layout.fillWidth: true
                    form: editing
                }

                FormField {
                    Layout.fillWidth: true
                    label: qsTr("Nome do input")
                    info: qsTr("Aparece na grade e no controle remoto.")
                    TTextField {
                        Layout.fillWidth: true
                        text: editing.value("name", "")
                        onTextEdited: editing.set("name", text)
                    }
                }

                FormField {
                    Layout.fillWidth: true
                    label: qsTr("Adicionar à aba")
                    TComboBox {
                        id: groupPicker
                        Layout.fillWidth: true
                        model: [{ id: "", name: qsTr("Só em Todos") }].concat(App.groups.options)
                        currentIndex: count > 0 ? indexOfValue((editing.value("groups", [])[0]) || "") : -1
                        onActivated: editing.set("groups", currentValue ? [currentValue] : [])
                    }
                }

                TSwitchRow {
                    Layout.fillWidth: true
                    title: qsTr("Mandar direto para o preview")
                    info: qsTr("Fica pronto para o próximo corte.")
                    checked: editing.value("toPreview", true)
                    onToggled: on => editing.set("toPreview", on)
                }

                Item { Layout.fillHeight: true }
            }
        }

        Rectangle { Layout.fillWidth: true; Layout.preferredHeight: 1; color: Theme.panelBorder }

        // Rodapé
        RowLayout {
            Layout.fillWidth: true
            Layout.preferredHeight: 64
            Layout.leftMargin: 20
            Layout.rightMargin: 16
            spacing: 10

            Text {
                Layout.fillWidth: true
                text: editing.problem.length > 0 ? editing.problem
                    : editing.kind === InputKind.Browser ? qsTr("Overlays com fundo transparente funcionam melhor como Overlay 1–4, por cima da câmera.")
                    : qsTr("Dê um nome que o voluntário reconheça na hora, como “Câmera Púlpito”.")
                color: editing.problem.length > 0 ? Theme.warning : Theme.textSecondary
                font.family: Theme.sans
                font.pixelSize: 12
                elide: Text.ElideRight
            }

            TButton {
                text: qsTr("Cancelar")
                onClicked: dialog.close()
            }

            TButton {
                text: qsTr("Adicionar input")
                fill: Theme.primary
                stroke: Theme.primary
                ink: Theme.textOnPrimary
                enabled: editing.kind >= 0 && editing.problem.length === 0
                onClicked: dialog.addInput()
            }
        }
    }
}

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

    // Abre no tipo que o tour sugere (ou Câmera), na aba que estava aberta na grade. No tour, a
    // sugestão depende de haver câmera ligada agora (sem nenhuma, a captura de tela). A lista de
    // câmeras é relida em segundo plano: o diálogo abre na hora com a anterior e se atualiza.
    function openForNew(group) {
        initialGroup = group || ""
        App.inputLibrary.cameras.refresh()
        App.tour.refreshCameras()
        chooseKind(App.tour.suggestedKind >= 0 ? App.tour.suggestedKind : InputKind.Camera)
        open()
    }

    function chooseKind(kind) {
        const draft = App.inputLibrary.newDraft(kind)
        draft.groups = initialGroup.length > 0 ? [initialGroup] : []
        draft.toPreview = App.tour.newToPreview // falso no passo do título do tour
        editing.draft = draft
    }

    function choosePluginType(plugin, typeId) {
        const draft = App.plugins.newDraft(plugin, typeId)
        draft.groups = initialGroup.length > 0 ? [initialGroup] : []
        draft.toPreview = App.tour.newToPreview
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
        if (editing.kind === InputKind.Network) { // o nome completo da fonte, "MÁQUINA (fonte)"
            editing.setSetting("ndiName", value)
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
    // foco ao ser clicado). O "Mandar direto para o preview" (toPreview) é feito pelo C++.
    function addInput() {
        dialog.contentItem.forceActiveFocus()
        App.draftPreview.clear()
        if (App.inputLibrary.add(editing.draft) < 0) {
            App.draftPreview.show(editing.draft)
            return
        }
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

    contentItem: Item {
        ColumnLayout {
            anchors.fill: parent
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

            // No tour, o que fazer no controle destacado (o cartão do tour fica sob o diálogo).
            TourDialogHint {
                Layout.fillWidth: true
                Layout.leftMargin: 20
                Layout.rightMargin: 12
                Layout.bottomMargin: 12
                message: tourGuide.message
            }

            Rectangle { id: headerRule; Layout.fillWidth: true; Layout.preferredHeight: 1; color: Theme.panelBorder }

            RowLayout {
                Layout.fillWidth: true
                Layout.fillHeight: true
                spacing: 0

                InputKindRail {
                    id: kindRail
                    Layout.preferredWidth: 220
                    Layout.fillHeight: true
                    currentKind: editing.kind
                    suggestedKind: App.tour.suggestedKind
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
                        readonly property bool transparent: editing.kind === InputKind.Browser
                                                            && editing.setting("transparent", true)

                        Layout.fillWidth: true
                        tag: transparent ? qsTr("SEM FUNDO") : ""
                        plugin: editing.kind === InputKind.Plugin
                    }

                    PluginDraftControls {
                        Layout.fillWidth: true
                        visible: editing.kind === InputKind.Plugin
                        form: editing
                    }

                    BrowserPreviewInfo {
                        visible: editing.kind === InputKind.Browser
                        Layout.fillWidth: true
                        form: editing
                    }

                    AddInputCommonFields {
                        id: commonFields
                        Layout.fillWidth: true
                        form: editing
                    }

                    Item { Layout.fillHeight: true }
                }
            }

            Rectangle { Layout.fillWidth: true; Layout.preferredHeight: 1; color: Theme.panelBorder }

            AddInputFooter {
                id: footer
                Layout.fillWidth: true
                Layout.preferredHeight: 64
                Layout.leftMargin: 20
                Layout.rightMargin: 16
                form: editing
                onCanceled: dialog.close()
                onAccepted: dialog.addInput()
            }
        }

        // Destaque do tour sobre o corpo do diálogo (abaixo da faixa), fora do layout.
        AddInputTour {
            id: tourGuide
            anchors.fill: parent
            anchors.topMargin: headerRule.y + headerRule.height
            form: editing
            rail: kindRail
            sourceField: inputForm.sourceField
            nameField: commonFields.nameField
            addButton: footer.addButton
            opened: dialog.opened
        }
    }
}

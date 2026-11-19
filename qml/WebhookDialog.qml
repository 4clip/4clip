import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

// Diálogo Novo/Editar webhook (design/mockup/WebhookNew, 1120×760): destino, segredo,
// cabeçalhos extras, eventos em grupos, política de tentativas e, à direita, o exemplo do
// evento focado com "Enviar teste". A validação é do App.webhooks (problem/add/update).
Popup {
    id: dialog

    property string focusedEvent: "input.program"

    modal: true
    dim: true
    padding: 0
    anchors.centerIn: Overlay.overlay
    width: Math.min(1120, (Overlay.overlay ? Overlay.overlay.width : 1120) - 48)
    height: Math.min(760, (Overlay.overlay ? Overlay.overlay.height : 760) - 48)
    closePolicy: Popup.CloseOnEscape

    function openForNew() {
        draftState.webhookId = ""
        draftState.draft = App.webhooks.blank()
        start(draftState.draft.events.length > 0 ? draftState.draft.events[0] : "input.program")
    }

    function openForEdit(id) {
        const draft = App.webhooks.webhook(id)
        if (draft.id === undefined)
            return
        draft.secret = "" // o segredo atual fica no cofre; só sai ao mostrar ou copiar
        draftState.webhookId = id
        draftState.draft = draft
        start(draft.events.length > 0 ? draft.events[0] : "input.program")
    }

    function start(eventName) {
        focusedEvent = eventName
        secret.revealed = false
        example.testState = ""
        example.testMessage = ""
        scroller.contentY = 0
        open()
        destination.focusName()
    }

    function save() {
        const ok = draftState.editing ? App.webhooks.update(draftState.webhookId, draftState.draft)
                                : App.webhooks.add(draftState.draft).length > 0
        if (ok)
            close()
    }

    WebhookDraftState { id: draftState }

    ModalTracker { watched: dialog }
    Overlay.modal: Rectangle { color: Theme.scrim }

    background: Rectangle {
        radius: Theme.radiusWindow
        color: Theme.panel
        border.color: Theme.panelBorder
    }

    contentItem: ColumnLayout {
        spacing: 0

        DialogHeader {
            Layout.fillWidth: true
            title: draftState.editing ? qsTr("Editar webhook") : qsTr("Novo webhook")
            subtitle: qsTr("Configurações · Webhooks")
            onCloseRequested: dialog.close()
        }

        Rectangle { Layout.fillWidth: true; Layout.preferredHeight: 1; color: Theme.panelBorder }

        RowLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            spacing: 0

            Flickable {
                id: scroller
                Layout.fillWidth: true
                Layout.fillHeight: true
                contentHeight: sections.implicitHeight + 40
                clip: true
                boundsBehavior: Flickable.StopAtBounds
                ScrollBar.vertical: ScrollBar {}

                ColumnLayout {
                    id: sections
                    x: 24
                    y: 20
                    width: scroller.width - 48
                    spacing: 22

                    WebhookDestinationFields { id: destination; Layout.fillWidth: true; form: draftState }
                    WebhookSecretField { id: secret; Layout.fillWidth: true; form: draftState }
                    WebhookHeadersEditor { Layout.fillWidth: true; form: draftState }
                    WebhookEventPicker {
                        Layout.fillWidth: true
                        form: draftState
                        focusedEvent: dialog.focusedEvent
                        onFocusRequested: name => dialog.focusedEvent = name
                    }
                    WebhookRetryFields { Layout.fillWidth: true; form: draftState }
                }
            }

            Rectangle { Layout.preferredWidth: 1; Layout.fillHeight: true; color: Theme.panelBorder }

            WebhookExamplePanel {
                id: example
                Layout.preferredWidth: 380
                Layout.fillHeight: true
                form: draftState
                focusedEvent: dialog.focusedEvent
            }
        }

        Rectangle { Layout.fillWidth: true; Layout.preferredHeight: 1; color: Theme.panelBorder }

        RowLayout {
            Layout.fillWidth: true
            Layout.preferredHeight: 64
            Layout.leftMargin: 16
            Layout.rightMargin: 16
            spacing: 10

            // Com nome e URL preenchidos, o motivo de não poder salvar aparece aqui.
            Text {
                readonly property bool showProblem: draftState.problem.length > 0
                                                    && draftState.value("name", "").length > 0
                                                    && draftState.value("url", "").length > 0
                Layout.fillWidth: true
                text: showProblem ? draftState.problem
                    : draftState.editing ? qsTr("As mudanças valem a partir do próximo envio.")
                    : qsTr("O webhook começa ativo. Você pode pausar ou editar depois na lista.")
                color: showProblem ? Theme.warningText : Theme.textSecondary
                font.family: Theme.sans
                font.pixelSize: 12
                wrapMode: Text.WordWrap
            }
            TButton {
                implicitHeight: 40
                leftPadding: 18
                rightPadding: 18
                ink: Theme.textButton
                text: qsTr("Cancelar")
                onClicked: dialog.close()
            }
            TButton {
                implicitHeight: 40
                leftPadding: 20
                rightPadding: 20
                enabled: draftState.problem.length === 0
                fill: Theme.primary
                stroke: Theme.primary
                ink: Theme.textOnPrimary
                text: draftState.editing ? qsTr("Salvar alterações")
                    : draftState.events.length > 0 ? qsTr("Criar webhook") : qsTr("Criar webhook (escolha eventos)")
                onClicked: dialog.save()
            }
        }
    }
}

import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

// Coluna "Exemplo de payload" do diálogo Novo webhook: o envelope do evento focado como sairia
// agora, e "Enviar teste" com o rascunho (antes de criar; não entra no histórico).
Rectangle {
    id: panel

    required property WebhookDraftState form
    property string focusedEvent
    // "" parado, "sending", "ok" ou "failed"; a mensagem vem do WebhookController::testFinished.
    property string testState: ""
    property string testMessage: ""

    readonly property var focusedInfo: findEvent(focusedEvent)

    function findEvent(name) {
        for (const group of App.webhooks.catalog) {
            const found = group.events.find(event => event.name === name)
            if (found)
                return found
        }
        return null
    }

    function sendTest() {
        testMessage = ""
        testState = App.webhooks.sendDraftTest(form.draft) ? "sending" : "failed"
        if (testState === "failed")
            testMessage = form.problem
    }

    color: Theme.frame

    Connections {
        target: App.webhooks
        function onTestFinished(webhookId: string, ok: bool, message: string) {
            if (webhookId.length > 0 || panel.testState !== "sending")
                return
            panel.testState = ok ? "ok" : "failed"
            panel.testMessage = message
        }
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 18
        anchors.topMargin: 20
        spacing: 12

        Text {
            text: qsTr("Exemplo de payload").toUpperCase()
            color: Theme.textSecondary
            font.family: Theme.sans
            font.pixelSize: 11
            font.weight: Font.Bold
            font.letterSpacing: 1.2
        }

        ColumnLayout {
            Layout.fillWidth: true
            spacing: 2
            Text {
                Layout.fillWidth: true
                text: panel.focusedInfo ? panel.focusedInfo.label : qsTr("Selecione um evento")
                color: Theme.text
                font.family: Theme.sans
                font.pixelSize: 14
                font.weight: Font.DemiBold
                wrapMode: Text.WordWrap
            }
            Text {
                visible: panel.focusedInfo !== null
                text: panel.focusedEvent
                color: Theme.accentText
                font.family: Theme.mono
                font.pixelSize: 12
            }
            Text {
                Layout.fillWidth: true
                visible: panel.focusedInfo !== null
                text: panel.focusedInfo ? panel.focusedInfo.when : ""
                color: Theme.textSecondary
                font.family: Theme.sans
                font.pixelSize: 12
                lineHeight: 1.15
                wrapMode: Text.WordWrap
            }
        }

        WebhookCodeView {
            Layout.fillWidth: true
            Layout.fillHeight: true
            text: panel.focusedInfo ? App.webhooks.examplePayload(panel.focusedEvent) : ""
            Accessible.name: qsTr("Exemplo de payload")
        }

        Text {
            Layout.fillWidth: true
            text: qsTr("Clique no nome de um evento à esquerda para ver o exemplo dele.")
            color: Theme.textSecondary
            font.family: Theme.sans
            font.pixelSize: 12
            wrapMode: Text.WordWrap
        }

        RowLayout {
            Layout.fillWidth: true
            spacing: 10

            TButton {
                implicitHeight: 38
                enabled: panel.testState !== "sending"
                text: qsTr("Enviar teste")
                onClicked: panel.sendTest()
            }
            Text {
                Layout.fillWidth: true
                text: panel.testState === "sending" ? qsTr("Enviando…") : panel.testMessage
                color: panel.testState === "ok" ? Theme.success
                     : panel.testState === "failed" ? Theme.dangerText : Theme.textSecondary
                font.family: Theme.sans
                font.pixelSize: 12
                wrapMode: Text.WordWrap
                Accessible.role: Accessible.StaticText
                Accessible.name: text
            }
        }
    }
}

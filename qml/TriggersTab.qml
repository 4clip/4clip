pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Layouts

// Aba do painel de propriedades. Gatilhos: ações ao entrar e sair do ar.
// Edita o rascunho `form` (InputDraftState); o painel aplica ao vivo e o
// TriggerController executa quando o program muda. Formato da lista em src/core/Trigger.h.
ColumnLayout {
    id: root

    property InputDraftState form

    readonly property var triggers: form ? form.value("triggers", []) : []

    spacing: 20

    function whenLabel(when) {
        return when === "offAir" ? qsTr("AO SAIR") : qsTr("AO ENTRAR")
    }

    function inputName(inputId) {
        const input = App.inputs.get(inputId)
        return input.name !== undefined ? input.name : qsTr("input %1").arg(inputId)
    }

    // Webhook é do computador: um preset de outra máquina (ou um webhook apagado) deixa o
    // gatilho sem alvo. `names` avisa quando um webhook é criado, renomeado ou apagado.
    function webhookMissing(trigger) {
        return trigger.action === "sendWebhook" && App.webhooks.names[trigger.webhook] === undefined
    }

    function describe(trigger) {
        switch (trigger.action) {
        case "sendWebhook":
            return webhookMissing(trigger) ? qsTr("Enviar webhook (apagado ou de outro computador; não será enviado)")
                                           : qsTr("Enviar webhook (%1)").arg(App.webhooks.names[trigger.webhook])
        case "overlayIn":
            return qsTr("Ligar Overlay %1 (%2)").arg(trigger.channel + 1).arg(inputName(trigger.input))
        case "overlayOut":
            return qsTr("Desligar Overlay %1").arg(trigger.channel + 1)
        case "startRecording":
            return qsTr("Começar a gravar")
        case "stopRecording":
            return qsTr("Parar a gravação")
        }
        return trigger.action
    }

    // Nome da função equivalente no vMix, para quem vem de lá.
    function functionName(trigger) {
        switch (trigger.action) {
        case "overlayIn":
            return "OverlayInput%1In · input %2".arg(trigger.channel + 1).arg(trigger.input)
        case "overlayOut":
            return "OverlayInput%1Out".arg(trigger.channel + 1)
        case "startRecording":
            return "StartRecording"
        case "stopRecording":
            return "StopRecording"
        case "sendWebhook":
            return "trigger.fired"
        }
        return ""
    }

    function remove(index) {
        const copy = triggers.slice()
        copy.splice(index, 1)
        form.set("triggers", copy)
    }

    function add(trigger) {
        form.set("triggers", triggers.concat([trigger]))
        editor.visible = false
    }




    FormSection {
        Layout.fillWidth: true
        title: qsTr("Gatilhos")
        info: qsTr("Ações automáticas quando este input entra ou sai do ar.")

        Text {
            visible: root.triggers.length === 0 && !editor.visible
            Layout.fillWidth: true
            text: qsTr("Nenhum gatilho.")
            color: Theme.textTertiary
            font.family: Theme.sans
            font.pixelSize: 12
        }

        Repeater {
            model: root.triggers

            TriggerCard {
                required property var modelData
                required property int index

                Layout.fillWidth: true
                when: root.whenLabel(modelData.when)
                action: root.describe(modelData)
                detail: root.functionName(modelData)
                warning: root.webhookMissing(modelData)
                onRemoveRequested: root.remove(index)
            }
        }

        TriggerEditor {
            id: editor
            Layout.fillWidth: true
            visible: false
            onAccepted: trigger => root.add(trigger)
            onCanceled: visible = false
        }

        TButton {
            visible: !editor.visible
            Layout.fillWidth: true
            implicitHeight: 40
            text: qsTr("+ Adicionar gatilho")
            fill: "transparent"
            ink: Theme.textSecondary
            onClicked: {
                editor.restart()
                editor.visible = true
            }
        }
    }
}

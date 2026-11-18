pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Layouts

// Formulário de um gatilho novo: quando, ação e, para overlays, canal e input; para
// "Enviar webhook", um dos webhooks deste computador (App.webhooks).
Rectangle {
    id: editorCard

    property string when: "onAir"
    property string action: "overlayIn"
    property int channel: 0
    property int input: -1
    property string webhook: ""
    readonly property bool usesChannel: action === "overlayIn" || action === "overlayOut"
    readonly property bool usesInput: action === "overlayIn"
    readonly property bool usesWebhook: action === "sendWebhook"
    readonly property bool complete: (!usesInput || input >= 0) && (!usesWebhook || webhook !== "")

    signal accepted(var trigger)
    signal canceled

    function restart() {
        when = "onAir"
        action = "overlayIn"
        channel = 0
        input = -1
        webhook = ""
        inputBox.currentIndex = -1
        webhookBox.currentIndex = -1
    }

    implicitHeight: editorBody.implicitHeight + 24
    radius: Theme.radiusCard
    color: Theme.card
    border.color: Theme.cardBorder

    ColumnLayout {
        id: editorBody
        anchors.fill: parent
        anchors.margins: 12
        spacing: 14

        FormField {
            Layout.fillWidth: true
            label: qsTr("Quando")

            RowLayout {
                Layout.fillWidth: true
                spacing: 8

                TChoiceButton {
                    Layout.fillWidth: true
                    text: qsTr("Ao entrar")
                    chosen: editorCard.when === "onAir"
                    onClicked: editorCard.when = "onAir"
                }

                TChoiceButton {
                    Layout.fillWidth: true
                    text: qsTr("Ao sair")
                    chosen: editorCard.when === "offAir"
                    onClicked: editorCard.when = "offAir"
                }
            }
        }

        FormField {
            Layout.fillWidth: true
            label: qsTr("Ação")

            GridLayout {
                Layout.fillWidth: true
                columns: 2
                rowSpacing: 8
                columnSpacing: 8

                Repeater {
                    model: [
                        { id: "overlayIn", name: qsTr("Ligar overlay") },
                        { id: "overlayOut", name: qsTr("Desligar overlay") },
                        { id: "startRecording", name: qsTr("Começar a gravar") },
                        { id: "stopRecording", name: qsTr("Parar a gravação") }
                    ]

                    TChoiceButton {
                        required property var modelData

                        Layout.fillWidth: true
                        text: modelData.name
                        chosen: editorCard.action === modelData.id
                        onClicked: editorCard.action = modelData.id
                    }
                }

                TChoiceButton {
                    Layout.fillWidth: true
                    text: qsTr("Enviar webhook")
                    chosen: editorCard.action === "sendWebhook"
                    onClicked: editorCard.action = "sendWebhook"
                }
            }
        }

        FormField {
            visible: editorCard.usesChannel
            Layout.fillWidth: true
            label: qsTr("Canal de overlay")

            RowLayout {
                Layout.fillWidth: true
                spacing: 8

                Repeater {
                    model: App.overlays.channelCount

                    TChoiceButton {
                        required property int index

                        Layout.fillWidth: true
                        text: String(index + 1)
                        chosen: editorCard.channel === index
                        Accessible.name: qsTr("Overlay %1").arg(index + 1)
                        onClicked: editorCard.channel = index
                    }
                }
            }
        }

        FormField {
            visible: editorCard.usesInput
            Layout.fillWidth: true
            label: qsTr("Input")
            info: qsTr("Input que aparece no overlay quando o gatilho dispara.")

            TComboBox {
                id: inputBox
                Layout.fillWidth: true
                model: App.inputs
                textRole: "name"
                valueRole: "inputId"
                currentIndex: -1
                displayText: currentIndex < 0 ? qsTr("Escolha um input") : currentText
                onActivated: editorCard.input = currentValue
            }
        }

        FormField {
            visible: editorCard.usesWebhook
            Layout.fillWidth: true
            label: qsTr("Webhook")
            info: qsTr("Recebe o evento trigger.fired com o input e o momento, mesmo sem assinar esse evento.")
            status: App.webhooks.hooks.count === 0 ? qsTr("Nenhum webhook. Cadastre em Configurações › Webhooks.") : ""
            statusIsWarning: App.webhooks.hooks.count === 0

            TComboBox {
                id: webhookBox
                Layout.fillWidth: true
                enabled: App.webhooks.hooks.count > 0
                model: App.webhooks.hooks
                textRole: "name"
                valueRole: "webhookId"
                currentIndex: -1
                displayText: currentIndex < 0 ? qsTr("Escolha um webhook") : currentText
                onActivated: editorCard.webhook = currentValue
            }
        }

        RowLayout {
            Layout.fillWidth: true
            spacing: 8

            Item { Layout.fillWidth: true }

            TButton {
                implicitHeight: 36
                text: qsTr("Cancelar")
                onClicked: editorCard.canceled()
            }

            TButton {
                implicitHeight: 36
                enabled: editorCard.complete
                text: qsTr("Adicionar")
                fill: Theme.primary
                stroke: Theme.primary
                onClicked: editorCard.accepted({
                    when: editorCard.when,
                    action: editorCard.action,
                    channel: editorCard.usesChannel ? editorCard.channel : 0,
                    input: editorCard.usesInput ? editorCard.input : -1,
                    webhook: editorCard.usesWebhook ? editorCard.webhook : ""
                })
            }
        }
    }
}

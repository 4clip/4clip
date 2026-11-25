import QtQuick
import QtQuick.Layouts

import FourclipUi

// Configurações › Assistente (docs/ASSISTENTE.md): ligar o assistente de IA (beta) e a chave de
// API da Anthropic. Vale para este computador: a chave fica no cofre do sistema.
ColumnLayout {
    id: page

    readonly property AssistantSettingsController settings: App.assistantSettings
    // O cofre recusou a última chave (estado da tela até a próxima tentativa).
    property bool refused: false

    spacing: 16

    function save(key) {
        page.refused = !page.settings.saveKey(key)
    }

    SettingsPageHeader {
        Layout.fillWidth: true
        title: qsTr("Assistente")
        description: qsTr("Peça em texto o que fazer no 4clip: preparar uma câmera, abrir um hino, começar a gravar. O assistente prepara no preview e pede confirmação antes de qualquer coisa ir ao ar.")
    }

    TSwitchRow {
        Layout.fillWidth: true
        title: qsTr("Mostrar o assistente (beta)")
        status: qsTr("O botão do assistente aparece na lateral direita da tela principal.")
        checked: page.settings.enabled
        onToggled: on => page.settings.enabled = on
    }

    FormField {
        Layout.fillWidth: true
        label: qsTr("Chave de API da Anthropic")
        info: qsTr("O assistente usa o Claude, da Anthropic. Crie uma chave no console da Anthropic; o uso é cobrado na sua conta de lá. A chave fica no cofre do sistema deste computador, nunca no preset.")
        status: page.refused ? qsTr("O cofre do sistema não guardou a chave. Tente de novo.")
              : page.settings.hasKey ? qsTr("Chave guardada neste computador: %1. Cole outra para trocar.").arg(page.settings.maskedKey)
              : qsTr("Nenhuma chave guardada.")
        statusIsWarning: page.refused

        RowLayout {
            Layout.fillWidth: true
            spacing: 8

            TTextField {
                id: keyInput
                Layout.fillWidth: true
                mono: true
                echoMode: showKey.checked ? TextInput.Normal : TextInput.Password
                placeholderText: page.settings.hasKey ? "••••••••••••••••" : qsTr("Cole a chave aqui (sk-ant-…)")
                Accessible.name: qsTr("Chave de API da Anthropic")
                onEditingFinished: {
                    if (text.trim().length > 0) {
                        page.save(text)
                        text = ""
                        showKey.checked = false // a próxima chave começa escondida
                    }
                }
            }
            TButton {
                id: showKey
                implicitHeight: 36
                checkable: true
                text: checked ? qsTr("Ocultar") : qsTr("Mostrar")
                enabled: keyInput.text.length > 0
            }
            TButton {
                implicitHeight: 36
                text: qsTr("Apagar")
                visible: page.settings.hasKey
                onClicked: page.settings.clearKey()
            }
            TButton {
                implicitHeight: 36
                text: qsTr("Criar chave ↗")
                onClicked: Qt.openUrlExternally("https://console.anthropic.com/settings/keys")
            }
        }
    }

    Rectangle {
        Layout.fillWidth: true
        implicitHeight: privacy.implicitHeight + 24
        radius: Theme.radiusCard
        color: Theme.card
        border.color: Theme.cardBorder

        ColumnLayout {
            id: privacy
            x: 14
            y: 12
            width: parent.width - 28
            spacing: 6

            Text {
                text: qsTr("O que vai para a nuvem")
                color: Theme.text
                font.family: Theme.sans
                font.pixelSize: 13
                font.weight: Font.DemiBold
            }
            Text {
                Layout.fillWidth: true
                text: qsTr("O pedido que você escreve e o estado do 4clip: nomes dos inputs, o que está no preview e no ar, gravação e transmissão. Vídeo, áudio, chaves de transmissão e endereços de páginas não saem do computador.")
                color: Theme.textSecondary
                font.family: Theme.sans
                font.pixelSize: 12
                lineHeight: 1.3
                wrapMode: Text.Wrap
            }
            Text {
                Layout.fillWidth: true
                text: qsTr("Sem internet o assistente não funciona; o resto do 4clip continua igual.")
                color: Theme.textSecondary
                font.family: Theme.sans
                font.pixelSize: 12
                wrapMode: Text.Wrap
            }
        }
    }
}

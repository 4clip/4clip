pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Layouts

// Formulário do input Stream (AddNetwork.dc.html, abas SRT e RTMP / URL): de onde vem o sinal,
// buffer e reconexão. O endereço fica em settings.url; a senha do SRT vai no rascunho como
// "passphrase" e o C++ a guarda no Keychain (InputSecrets), nunca no preset.
ColumnLayout {
    id: root

    property InputDraftState form
    readonly property string url: form.setting("url", "")
    readonly property bool isSrt: StreamUrls.protocolName(url) === "SRT"
    // Aba de URL escolhida: fica nela enquanto o operador digita, mesmo um srt:// (só ao terminar
    // de digitar um endereço SRT o formulário passa para a aba SRT).
    property bool urlTabChosen: false
    readonly property bool showSrt: isSrt && !urlTabChosen

    spacing: 20

    // Trocar de aba começa um endereço novo: SRT escutando na primeira porta livre, ou vazio
    // para colar.
    function chooseSrt(srt) {
        urlTabChosen = !srt
        if (srt === isSrt)
            return
        form.setSetting("srtMode", "listener")
        form.setSetting("url", srt ? StreamUrls.listenerUrl(App.inputLibrary.freeListenerPort(form.inputId)) : "")
    }

    // Só nas propriedades (input já adicionado): o sinal agora e "Reconectar".
    StreamSignalStatus {
        visible: root.form.inputId >= 0
        Layout.fillWidth: true
        inputId: root.form.inputId
        listener: root.isSrt && root.form.setting("srtMode", "listener") === "listener"
        port: StreamUrls.portOf(root.url)
        url: root.url
        reconnect: root.form.setting("reconnect", true)
    }

    FormSection {
        Layout.fillWidth: true
        title: qsTr("Protocolo")

        RowLayout {
            Layout.fillWidth: true
            spacing: 8

            TChoiceButton {
                Layout.fillWidth: true
                text: qsTr("SRT")
                chosen: root.showSrt
                Accessible.name: qsTr("Receber por SRT")
                onClicked: root.chooseSrt(true)
            }
            TChoiceButton {
                Layout.fillWidth: true
                text: qsTr("RTMP, HLS ou outro endereço")
                chosen: !root.showSrt
                onClicked: root.chooseSrt(false)
            }
        }
    }

    Loader {
        Layout.fillWidth: true
        sourceComponent: root.showSrt ? srtFields : urlFields
    }

    Component {
        id: srtFields
        StreamSrtFields { form: root.form }
    }

    Component {
        id: urlFields
        StreamUrlFields {
            form: root.form
            onSrtEntered: Qt.callLater(() => root.urlTabChosen = false)
        }
    }

    FormSection {
        Layout.fillWidth: true
        title: qsTr("Buffer e reconexão")

        FormField {
            Layout.fillWidth: true
            label: qsTr("Buffer")
            info: qsTr("Guarda um pouco do sinal antes de mostrar. Internet instável? Use Estável.")

            RowLayout {
                Layout.fillWidth: true
                spacing: 8

                Repeater {
                    model: [
                        { id: "lowLatency", name: qsTr("Baixa latência"), hint: qsTr("Mesma rede, cabo") },
                        { id: "stable", name: qsTr("Estável"), hint: qsTr("Internet, Wi-Fi") }
                    ]

                    delegate: TChoiceButton {
                        required property var modelData

                        Layout.fillWidth: true
                        implicitHeight: 48
                        text: modelData.name
                        subtitle: modelData.hint
                        chosen: root.form.setting("buffering", "stable") === modelData.id
                        onClicked: root.form.setSetting("buffering", modelData.id)
                    }
                }
            }
        }

        TSwitchRow {
            Layout.fillWidth: true
            title: qsTr("Reconectar sozinho")
            info: qsTr("Se o sinal cair, o 4clip tenta voltar sozinho. Desligado, o 4clip para de tentar e você usa “Reconectar” nas propriedades do input.")
            checked: root.form.setting("reconnect", true)
            onToggled: on => root.form.setSetting("reconnect", on)
        }

        StreamRetryChoice {
            visible: root.form.setting("reconnect", true)
            Layout.fillWidth: true
            form: root.form
        }

        // Nas duas abas (o SRT também traz som). Ligar e desligar não reconecta o stream.
        TSwitchRow {
            Layout.fillWidth: true
            title: qsTr("Receber o áudio do stream")
            info: qsTr("Desligue para usar só a imagem.")
            checked: root.form.setting("receiveAudio", true)
            onToggled: on => root.form.setSetting("receiveAudio", on)
        }
    }
}

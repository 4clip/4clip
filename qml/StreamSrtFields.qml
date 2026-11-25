pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Layouts

// Aba SRT do input Stream (AddNetwork.dc.html): quem inicia a conexão, endereço e porta,
// Stream ID, latência e senha. O endereço é editado pelo C++ (StreamUrls), que mantém os outros
// parâmetros dele, e fica em settings.url. Os campos de texto guardam o que o operador digita
// (sem binding de volta pelo endereço): "192.168.0.20:9000" a meio caminho não some.
ColumnLayout {
    id: root

    property InputDraftState form
    readonly property string url: form.setting("url", "")
    readonly property bool listener: form.setting("srtMode", "listener") === "listener"
    readonly property int port: StreamUrls.portOf(url)
    readonly property int latency: form.setting("latencyMs", StreamUrls.defaultLatencyMs)

    spacing: 20

    function setMode(mode) {
        let next = StreamUrls.forMode(url, mode)
        if (StreamUrls.portOf(next) <= 0)
            next = StreamUrls.withPort(next, App.inputLibrary.freeListenerPort(form.inputId))
        hostField.text = ""
        form.setSetting("srtMode", mode)
        form.setSetting("url", next)
    }

    FormSection {
        Layout.fillWidth: true
        title: qsTr("Quem inicia a conexão")
        info: qsTr("Listener é o mais comum para receber de outra igreja ou de um celular: o 4clip espera numa porta. Caller: o 4clip conecta num endereço e porta que você informa.")

        RowLayout {
            Layout.fillWidth: true
            spacing: 8

            Repeater {
                model: [
                    { id: "listener", name: qsTr("Listener"), hint: qsTr("O outro lado chama o 4clip") },
                    { id: "caller", name: qsTr("Caller"), hint: qsTr("O 4clip chama o outro lado") }
                ]

                delegate: TChoiceButton {
                    required property var modelData

                    Layout.fillWidth: true
                    implicitHeight: 48
                    text: modelData.name
                    subtitle: modelData.hint
                    chosen: root.form.setting("srtMode", "listener") === modelData.id
                    onClicked: root.setMode(modelData.id)
                }
            }
        }
    }

    FormSection {
        Layout.fillWidth: true
        title: qsTr("Endereço")

        RowLayout {
            Layout.fillWidth: true
            spacing: 12

            StreamListenAddressField {
                visible: root.listener
                Layout.fillWidth: true
                form: root.form
            }
            FormField {
                visible: !root.listener
                Layout.fillWidth: true
                label: qsTr("Endereço do outro lado")
                TTextField {
                    id: hostField
                    Layout.fillWidth: true
                    mono: true
                    placeholderText: "192.168.0.20"
                    Accessible.name: qsTr("Endereço do outro lado")
                    Component.onCompleted: text = root.listener ? "" : StreamUrls.hostOf(root.url)
                    onTextEdited: root.form.setSetting("url", StreamUrls.withHost(root.url, text))
                }
            }
            FormField {
                Layout.preferredWidth: 120
                label: qsTr("Porta")
                TTextField {
                    Layout.fillWidth: true
                    mono: true
                    text: root.port > 0 ? String(root.port) : ""
                    validator: IntValidator { bottom: 1; top: 65535 }
                    Accessible.name: qsTr("Porta")
                    onTextEdited: root.form.setSetting("url", StreamUrls.withPort(root.url, parseInt(text) || 0))
                }
            }
        }

        FormField {
            Layout.fillWidth: true
            label: qsTr("Stream ID (opcional)")
            info: qsTr("Só se o servidor ou quem envia pedir.")
            TTextField {
                Layout.fillWidth: true
                mono: true
                Accessible.name: qsTr("Stream ID")
                Component.onCompleted: text = StreamUrls.streamIdOf(root.url)
                onTextEdited: root.form.setSetting("url", StreamUrls.withStreamId(root.url, text))
            }
        }

        StreamSenderAddress {
            visible: root.listener && root.port > 0
            Layout.fillWidth: true
            url: root.url
            latency: root.latency
        }
    }

    FormSection {
        Layout.fillWidth: true
        title: qsTr("Latência e segurança")

        TSliderRow {
            label: qsTr("Latência")
            info: qsTr("Na mesma rede, 120 ms basta. Pela internet, use 3 a 4 vezes o ping (ex.: 500 a 1000 ms). Mais latência = menos travadas.")
            display: qsTr("%1 ms").arg(root.latency)
            from: StreamUrls.minLatencyMs
            to: StreamUrls.maxLatencyMs
            stepSize: 10
            value: root.latency
            onMoved: value => root.form.setSetting("latencyMs", Math.round(value))
        }

        StreamPassphraseField {
            Layout.fillWidth: true
            form: root.form
        }
    }
}

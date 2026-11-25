import QtQuick
import QtQuick.Layouts

// Aba "RTMP, HLS ou outro endereço" do input Stream: o operador cola o link inteiro. Um srt://
// colado aqui vale também: o C++ escolhe o modo (com servidor, o 4clip chama) e, ao terminar de
// digitar, o formulário passa para a aba SRT (srtEntered).
FormSection {
    id: root

    property InputDraftState form
    readonly property string url: form.setting("url", "")
    readonly property string protocol: StreamUrls.protocolName(url)

    signal srtEntered()

    title: qsTr("Endereço do stream")

    FormField {
        Layout.fillWidth: true
        label: qsTr("URL")
        info: qsTr("Para receber de um servidor RTMP, cole o link com a chave. HLS é o link que termina em .m3u8. Também valem srt://, rtsp:// (câmera IP), rist:// e udp://.")
        status: root.url.length === 0 ? ""
              : root.protocol.length > 0 ? qsTr("Protocolo reconhecido: %1").arg(root.protocol)
              : qsTr("Protocolo não reconhecido.")
        statusIsWarning: root.url.length > 0 && root.protocol.length === 0

        TTextField {
            Layout.fillWidth: true
            mono: true
            text: root.url
            placeholderText: qsTr("rtmp://servidor/live/chave")
            Accessible.name: qsTr("Endereço do stream")
            onTextEdited: root.form.set("settings", StreamUrls.withPastedUrl(root.form.value("settings", {}), text))
            onEditingFinished: {
                if (root.protocol === "SRT")
                    root.srtEntered()
            }
        }
    }
}

import QtQuick
import QtQuick.Layouts

// Endereço público da transmissão (opcional): onde as pessoas assistem. O 4clip transmite por
// RTMP e não descobre isso sozinho; o endereço vai em `watch_url` do webhook stream.started.
// Só http/https: outro texto fica no campo com o aviso e não é guardado.
FormField {
    id: field

    property string destinationId
    property string watchUrl
    property int number: 1
    readonly property bool refused: !App.streaming.acceptsWatchUrl(input.text)

    label: qsTr("Endereço público da transmissão")
    info: qsTr("Opcional. É o endereço onde as pessoas assistem, como a página do canal ou do vídeo. O site da igreja recebe esse endereço quando a transmissão começa (webhook stream.started, campo watch_url).")
    status: field.refused ? qsTr("Use um endereço que comece com http:// ou https://. O endereço anterior continua valendo.") : ""
    statusIsWarning: true

    TTextField {
        id: input
        Layout.fillWidth: true
        mono: true
        text: field.watchUrl
        placeholderText: "https://"
        Accessible.name: qsTr("Endereço público do destino %1").arg(field.number)
        onEditingFinished: App.streaming.updateDestination(field.destinationId, { "watchUrl": text })
    }
}

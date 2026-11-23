import QtQuick
import QtQuick.Layouts

// Encoder, taxa do áudio e mixagem de um destino de transmissão (StreamDestinationCard). A
// mixagem não está no mockup Streaming: entra ao lado do áudio, como pede Configurações › Áudio
// ("O Master é o que vai para a transmissão e a gravação, a menos que você escolha outro bus").
GridLayout {
    id: fields

    required property var destination // item de App.streaming.destinations
    required property int number
    signal changeRequested(string field, var value)

    readonly property bool busOff: destination.audioMix !== destination.audioMixEffective

    columns: 2
    columnSpacing: 12
    rowSpacing: 12

    FormField {
        Layout.fillWidth: true
        Layout.preferredWidth: 1
        label: qsTr("Encoder de vídeo")
        TComboBox {
            Layout.fillWidth: true
            model: [{ id: "hardware", name: qsTr("Hardware · Apple VideoToolbox (recomendado)") },
                    { id: "software", name: qsTr("Software · x264 (usa mais CPU)") }]
            currentIndex: count > 0 ? indexOfValue(fields.destination.encoder) : -1
            Accessible.name: qsTr("Encoder do destino %1").arg(fields.number)
            onActivated: fields.changeRequested("encoder", currentValue)
        }
    }
    FormField {
        Layout.fillWidth: true
        Layout.preferredWidth: 1
        label: qsTr("Áudio")
        TComboBox {
            Layout.fillWidth: true
            model: [{ id: 128, name: qsTr("AAC · 128 kbps") },
                    { id: 160, name: qsTr("AAC · 160 kbps (padrão)") },
                    { id: 256, name: qsTr("AAC · 256 kbps (louvor com banda)") }]
            currentIndex: count > 0 ? indexOfValue(fields.destination.audioKbps) : -1
            Accessible.name: qsTr("Áudio do destino %1").arg(fields.number)
            onActivated: fields.changeRequested("audioKbps", currentValue)
        }
    }
    FormField {
        Layout.fillWidth: true
        Layout.columnSpan: 2
        label: qsTr("Mixagem do áudio")
        info: qsTr("O Master leva tudo. Um bus leva só os canais do mixer enviados a ele; o som de vídeos, páginas e vinhetas fica só no Master, e o limiter do Master não passa para o bus.")
        status: fields.busOff ? qsTr("O bus escolhido está desligado: vai o Master.") : ""
        statusIsWarning: true

        AudioMixCombo {
            Layout.fillWidth: true
            mix: fields.destination.audioMix
            Accessible.name: qsTr("Mixagem do áudio do destino %1").arg(fields.number)
            onChosen: choice => fields.changeRequested("audioMix", choice)
        }
    }
}

pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Layouts

// Configurações › Transmissão (design/mockup/Streaming): até 3 destinos ao mesmo tempo,
// uso de internet e comportamento. O botão Transmitir liga todos os destinos ativos.
ColumnLayout {
    id: page

    readonly property var streaming: App.streaming

    spacing: 20

    Column {
        Layout.fillWidth: true
        spacing: 4
        Text {
            text: qsTr("Transmissão")
            color: Theme.text
            font.family: Theme.sans
            font.pixelSize: 20
            font.weight: Font.DemiBold
        }
        Text {
            width: parent.width
            text: qsTr("Até 3 destinos ao mesmo tempo. O botão Transmitir da tela principal liga todos os destinos ativos.")
            color: Theme.textSecondary
            font.family: Theme.sans
            font.pixelSize: 13
            wrapMode: Text.WordWrap
        }
    }

    PresetPartNotice {
        Layout.fillWidth: true
        part: "streaming"
        text: qsTr("Este preset não guarda a transmissão: os destinos e ajustes desta tela não vão para o arquivo ao salvar.")
    }

    StreamingUsage { Layout.fillWidth: true }

    Repeater {
        model: page.streaming.destinations

        StreamDestinationCard {
            required property var modelData
            required property int index
            Layout.fillWidth: true
            destination: modelData
            number: index + 1
        }
    }

    StreamDestinationAdder {
        Layout.fillWidth: true
        visible: page.streaming.canAddDestination
        number: page.streaming.destinations.length + 1
    }

    FormSection {
        Layout.fillWidth: true
        title: qsTr("Comportamento")

        TSwitchRow {
            Layout.fillWidth: true
            title: qsTr("Reconexão automática")
            info: qsTr("Se a internet cair, tenta de novo a cada 5 s por até 10 min.")
            checked: page.streaming.reconnect
            onToggled: on => page.streaming.reconnect = on
        }
        TSwitchRow {
            Layout.fillWidth: true
            title: qsTr("Iniciar gravação junto com a transmissão")
            info: qsTr("Garante uma cópia da transmissão no computador, mesmo se a internet falhar.")
            checked: page.streaming.recordWithStream
            onToggled: on => page.streaming.recordWithStream = on
        }
    }
}

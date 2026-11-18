import QtQuick
import QtQuick.Layouts

// Configurações › Áudio (design/mockup/SettingsAudio): saída de monitoramento, padrões do
// Master e, na etapa 4, buses auxiliares e roteamento. Vale na hora.
ColumnLayout {
    id: page

    readonly property var audio: App.audioSettings

    spacing: 16

    Component.onCompleted: audio.refreshDevices()

    SettingsPageHeader {
        Layout.fillWidth: true
        title: qsTr("Áudio")
        description: qsTr("Para onde o som sai e quais inputs vão para cada bus. O Master é o que vai para a transmissão e a gravação, a menos que você escolha outro bus.")
    }

    AudioDevicesCard {
        Layout.fillWidth: true
        audio: page.audio
    }

    AudioMasterCard {
        Layout.fillWidth: true
        audio: page.audio
    }

    AudioBusesCard { Layout.fillWidth: true }

    RowLayout {
        Layout.fillWidth: true
        Item { Layout.fillWidth: true }
        TButton {
            text: qsTr("Restaurar padrões")
            onClicked: page.audio.restoreDefaults()
        }
    }
}

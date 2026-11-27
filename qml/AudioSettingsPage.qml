import QtQuick
import QtQuick.Layouts

import FourclipUi

// Configurações › Áudio (design/mockup/SettingsAudio): saídas (monitoramento, fones, taxa),
// padrões do Master, buses auxiliares A–E e roteamento dos canais do mixer. Vale na hora.
ColumnLayout {
    id: page

    readonly property AudioSettingsController audio: App.audioSettings

    spacing: 16

    Component.onCompleted: audio.refreshDevices()

    SettingsPageHeader {
        Layout.fillWidth: true
        title: qsTr("Áudio")
        description: qsTr("Para onde o som sai e quais canais do mixer vão para cada bus. O Master é o que vai para a transmissão e a gravação, a menos que você escolha outro bus.")
    }

    ComputerOutputCard {
        Layout.fillWidth: true
    }

    AudioDevicesCard {
        Layout.fillWidth: true
        audio: page.audio
    }

    AudioMasterCard {
        Layout.fillWidth: true
        audio: page.audio
    }

    AudioBusesCard {
        Layout.fillWidth: true
        audio: page.audio
    }

    AudioRoutingCard {
        Layout.fillWidth: true
        audio: page.audio
    }

    RowLayout {
        Layout.fillWidth: true
        Item { Layout.fillWidth: true }
        TButton {
            text: qsTr("Restaurar padrões")
            onClicked: page.audio.restoreDefaults()
        }
    }
}

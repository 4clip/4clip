import QtQuick
import QtQuick.Layouts

import TakeUi

// Configurações › Áudio › Dispositivos: onde a técnica ouve e a taxa de amostragem.
SettingsCard {
    id: card

    required property AudioSettingsController audio
    readonly property var settings: audio.settings

    // "Nenhuma" primeiro; uma saída guardada que sumiu aparece marcada.
    function deviceChoices() {
        const choices = [{ id: "", name: qsTr("Nenhuma (só transmissão e gravação)") }]
        for (const device of audio.outputDevices)
            choices.push({ id: device.id,
                           name: device.missing ? qsTr("%1 (desconectada)").arg(device.name) : device.name })
        return choices
    }

    title: qsTr("Dispositivos")

    GridLayout {
        Layout.fillWidth: true
        columns: 3
        columnSpacing: 12
        rowSpacing: 12

        FormField {
            Layout.fillWidth: true
            Layout.preferredWidth: 1
            Layout.alignment: Qt.AlignTop
            // Hoje só os canais do mixer são monitorados; vira "Saída do Master" (mockup)
            // quando houver um bus Master na libobs (etapa 4).
            label: qsTr("Saída de monitoramento")
            info: qsTr("Onde você ouve os canais do mixer na técnica. O som continua indo para a transmissão e a gravação.")

            TComboBox {
                Layout.fillWidth: true
                model: card.deviceChoices()
                currentIndex: count > 0 ? indexOfValue(card.settings.monitorDevice) : -1
                Accessible.name: qsTr("Saída de monitoramento")
                onActivated: card.audio.update({ monitorDevice: currentValue })
            }
        }

        // Etapa 4: o "Solo nos fones" de cada input precisa dos buses na libobs.
        FormField {
            Layout.fillWidth: true
            Layout.preferredWidth: 1
            Layout.alignment: Qt.AlignTop
            label: qsTr("Saída dos fones")
            info: qsTr("Recebe o \"Solo nos fones\" de cada input.")
            enabled: false
            opacity: 0.45

            TComboBox {
                Layout.fillWidth: true
                model: [{ id: "master", name: qsTr("Mesma do monitoramento") }]
                currentIndex: 0
                Accessible.name: qsTr("Saída dos fones")
            }
        }

        // Etapa 4: trocar a taxa exige reiniciar o áudio da libobs; hoje é sempre 48 kHz.
        FormField {
            Layout.fillWidth: true
            Layout.preferredWidth: 1
            Layout.alignment: Qt.AlignTop
            label: qsTr("Taxa de amostragem")
            info: qsTr("48 kHz é o padrão de vídeo. Use o mesmo da mesa de som.")
            enabled: false

            RowLayout {
                Layout.fillWidth: true
                spacing: 6
                TChoiceButton {
                    Layout.fillWidth: true
                    Layout.preferredWidth: 1
                    text: qsTr("44,1 kHz")
                    opacity: 0.45
                }
                TChoiceButton {
                    Layout.fillWidth: true
                    Layout.preferredWidth: 1
                    text: qsTr("48 kHz")
                    chosen: true
                }
            }
        }
    }
}

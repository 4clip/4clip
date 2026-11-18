import QtQuick
import QtQuick.Layouts

import TakeUi

// Configurações › Áudio › Dispositivos: onde a técnica ouve, a saída dos fones e a taxa de
// amostragem (deste computador).
SettingsCard {
    id: card

    required property AudioSettingsController audio
    readonly property var settings: audio.settings
    readonly property SampleRateController sampleRate: App.sampleRate

    // O que os fones podem ouvir: o Master e os buses ativos.
    function mixChoices() {
        const choices = [{ id: 0, name: qsTr("Master") }]
        for (const bus of audio.activeBuses)
            choices.push({ id: bus.mix, name: bus.name.length > 0 ? qsTr("Bus %1 · %2").arg(bus.letter).arg(bus.name)
                                                                  : qsTr("Bus %1").arg(bus.letter) })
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
            // Monitoramento da libobs: só os canais do mixer. O Master inteiro (com o som dos
            // inputs) se ouve pela saída dos fones.
            label: qsTr("Saída de monitoramento")
            info: qsTr("Onde você ouve os canais do mixer na técnica. O som continua indo para a transmissão e a gravação.")
            // Mesmo dispositivo dos fones: tocar os dois daria eco (AudioSettings::monitoringDevice).
            status: card.audio.monitorSharesHeadphones
                    ? qsTr("Mesmo dispositivo dos fones: o monitoramento fica desligado e você ouve o que os fones ouvem.")
                    : ""
            statusIsWarning: true

            AudioOutputCombo {
                Layout.fillWidth: true
                audio: card.audio
                deviceId: card.settings.monitorDevice
                noneLabel: qsTr("Nenhuma (só transmissão e gravação)")
                Accessible.name: qsTr("Saída de monitoramento")
                onChosen: id => card.audio.update({ monitorDevice: id })
            }
        }

        FormField {
            Layout.fillWidth: true
            Layout.preferredWidth: 1
            Layout.alignment: Qt.AlignTop
            label: qsTr("Saída dos fones")
            info: qsTr("Um dispositivo para ouvir o Master ou um bus ativo, separado do monitoramento.")

            AudioOutputCombo {
                Layout.fillWidth: true
                audio: card.audio
                deviceId: card.settings.headphonesDevice
                noneLabel: qsTr("Nenhuma")
                Accessible.name: qsTr("Saída dos fones")
                onChosen: id => card.audio.update({ headphonesDevice: id })
            }
            TComboBox {
                Layout.fillWidth: true
                enabled: card.settings.headphonesDevice.length > 0
                model: card.mixChoices()
                // O controlador garante que a mixagem guardada está na lista (bus desligado: Master).
                // Ler `count` refaz a conta quando a lista chega.
                currentIndex: count > 0 ? indexOfValue(card.settings.headphonesMix) : -1
                Accessible.name: qsTr("O que ouvir nos fones")
                onActivated: index => card.audio.update({ headphonesMix: valueAt(index) })
            }
        }

        // Vale ao reabrir: a libobs só troca a taxa sem nada no ar e sem fontes de áudio vivas.
        FormField {
            Layout.fillWidth: true
            Layout.preferredWidth: 1
            Layout.alignment: Qt.AlignTop
            label: qsTr("Taxa de amostragem")
            info: qsTr("48 kHz é o padrão de vídeo. Use o mesmo da mesa de som. Vale para este computador.")
            status: card.sampleRate.restartNeeded ? qsTr("Vale ao reabrir o Take.") : ""
            statusIsWarning: true

            RowLayout {
                Layout.fillWidth: true
                spacing: 6
                TChoiceButton {
                    Layout.fillWidth: true
                    Layout.preferredWidth: 1
                    text: qsTr("44,1 kHz")
                    chosen: card.sampleRate.chosen === 44100
                    onClicked: card.sampleRate.choose(44100)
                }
                TChoiceButton {
                    Layout.fillWidth: true
                    Layout.preferredWidth: 1
                    text: qsTr("48 kHz")
                    chosen: card.sampleRate.chosen === 48000
                    onClicked: card.sampleRate.choose(48000)
                }
            }
        }
    }
}

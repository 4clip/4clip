import QtQuick
import QtQuick.Layouts

import FourclipUi

// Configurações › Áudio › Master e padrões: interruptores à esquerda, níveis à direita.
SettingsCard {
    id: card

    required property AudioSettingsController audio
    readonly property var settings: audio.settings

    title: qsTr("Master e padrões")

    RowLayout {
        Layout.fillWidth: true
        spacing: 16

        ColumnLayout {
            Layout.fillWidth: true
            Layout.preferredWidth: 1
            Layout.alignment: Qt.AlignTop
            spacing: 6

            // Desligado até a fase 2 do desenho: precisa do "Sempre ligado" no motor. Hoje todo
            // input já segue o vídeo (a libobs só soma o program), então mostra o padrão guardado
            // (ligado) sem deixar trocar.
            TSwitchRow {
                Layout.fillWidth: true
                title: qsTr("Áudio segue vídeo em novos inputs")
                info: qsTr("O som só abre quando o input entra no program. Bom para câmeras e vídeos.")
                checked: card.settings.newInputsFollowVideo
                enabled: false
                opacity: 0.45
            }
            // Limiter de pico no Master do 4clip, antes da transmissão, da gravação e do loudness.
            // Os buses A–E não passam por ele.
            TSwitchRow {
                Layout.fillWidth: true
                title: qsTr("Limiter no Master")
                info: qsTr("Protege a transmissão contra picos e distorção")
                checked: card.settings.limiter
                onToggled: on => card.audio.update({ limiter: on })
            }
            // Vale ao criar câmeras e NDI (InputsController::newDraft); as que já existem não mudam.
            TSwitchRow {
                Layout.fillWidth: true
                title: qsTr("Mutar microfone das câmeras novas")
                info: qsTr("A maioria das igrejas usa o som da mesa, não da câmera")
                checked: card.settings.muteNewCameras
                onToggled: on => card.audio.update({ muteNewCameras: on })
            }
            // Só os canais do mixer: a libobs não tem mono na soma de uma mixagem, então o
            // "Master em mono" do mockup vira mono nos canais.
            TSwitchRow {
                Layout.fillWidth: true
                title: qsTr("Canais do mixer em mono")
                info: qsTr("Útil se a mesa manda só um lado do estéreo")
                checked: card.settings.mono
                onToggled: on => card.audio.update({ mono: on })
            }
        }

        ColumnLayout {
            Layout.fillWidth: true
            Layout.preferredWidth: 1
            Layout.alignment: Qt.AlignTop
            spacing: 16

            TSliderRow {
                label: qsTr("Volume de referência (nível alvo)")
                info: qsTr("Os medidores ficam amarelos acima deste nível. -18 dBFS é o padrão de broadcast.")
                display: qsTr("%1 dBFS").arg(card.settings.referenceDb)
                from: -24
                to: -12
                stepSize: 1
                value: card.settings.referenceDb
                onMoved: value => card.audio.update({ referenceDb: Math.round(value) })
            }
            TSliderRow {
                label: qsTr("Atraso de sincronia do mixer")
                info: qsTr("Atrasa o som da mesa e dos microfones para acompanhar a imagem das câmeras.")
                display: qsTr("%1 ms").arg(card.settings.syncOffsetMs)
                from: 0
                to: 500
                stepSize: 10
                value: card.settings.syncOffsetMs
                onMoved: value => card.audio.update({ syncOffsetMs: Math.round(value) })
            }
            // Como no mockup: o teto só aparece com o limiter ligado.
            TSliderRow {
                visible: card.settings.limiter
                label: qsTr("Teto do limiter")
                info: qsTr("Nenhum som do Master passa deste nível. Evita estouro quando a música fica forte.")
                display: qsTr("%1 dBFS").arg(Number(card.settings.limiterCeilingDb).toLocaleString(Qt.locale(), "f", 1))
                from: -6
                to: 0
                stepSize: 0.5
                value: card.settings.limiterCeilingDb
                onMoved: value => card.audio.update({ limiterCeilingDb: value }) // o passo fica com AudioSettings
            }
        }
    }
}

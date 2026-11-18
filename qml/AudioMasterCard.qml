import QtQuick
import QtQuick.Layouts

import TakeUi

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

            // Etapa 4: padrões de novos inputs entram com os buses e o "segue vídeo".
            TSwitchRow {
                Layout.fillWidth: true
                title: qsTr("Áudio segue vídeo em novos inputs")
                info: qsTr("O som só abre quando o input entra no program. Bom para câmeras e vídeos.")
                enabled: false
                opacity: 0.45
            }
            // Etapa 4: precisa de um bus Master de verdade na libobs.
            TSwitchRow {
                Layout.fillWidth: true
                title: qsTr("Limiter no Master")
                info: qsTr("Protege a transmissão contra picos e distorção")
                enabled: false
                opacity: 0.45
            }
            // Etapa 4: junto com os padrões de novos inputs.
            TSwitchRow {
                Layout.fillWidth: true
                title: qsTr("Mutar microfone das câmeras novas")
                info: qsTr("Quase sempre o som vem da mesa, não da câmera")
                enabled: false
                opacity: 0.45
            }
            // Só os canais do mixer; "Master em mono" (mockup) quando houver o bus (etapa 4).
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
            // Etapa 4: junto com o limiter no Master.
            TSliderRow {
                label: qsTr("Teto do limiter")
                info: qsTr("Nenhum som do Master passa deste nível. Evita estouro quando a música fica forte.")
                display: qsTr("%1 dBFS").arg(Number(-1).toLocaleString(Qt.locale(), "f", 1))
                from: -6
                to: 0
                stepSize: 0.5
                value: -1
                enabled: false
                opacity: 0.45
            }
        }
    }
}

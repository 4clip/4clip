pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

// Aba do painel de propriedades. Áudio: ganho, atraso e efeitos.
// Edita o rascunho `form` (InputDraftState); o painel aplica ao vivo.
ColumnLayout {
    id: root

    property InputDraftState form

    // Tipos sem som mostram um aviso no lugar dos controles (regra em InputKind::hasAudio).
    readonly property bool hasAudio: !form || App.inputLibrary.hasAudio(form.kind)

    readonly property real gainDb: form ? form.part("audio", "gainDb", 0) : 0
    readonly property int delayMs: form ? form.part("audio", "delayMs", 0) : 0

    spacing: 20

    function signed(value, decimals) {
        return (value > 0 ? "+" : "") + Number(value).toLocaleString(Qt.locale(), "f", decimals)
    }

    Text {
        visible: !root.hasAudio
        Layout.fillWidth: true
        text: qsTr("Este input não tem áudio.")
        color: Theme.textSecondary
        font.family: Theme.sans
        font.pixelSize: 12
        wrapMode: Text.WordWrap
    }

    TSliderRow {
        visible: root.hasAudio
        label: qsTr("Ganho")
        display: qsTr("%1 dB").arg(root.signed(root.gainDb, 1))
        from: -24
        to: 24
        stepSize: 0.5
        value: root.gainDb
        onMoved: value => root.form.setPart("audio", "gainDb", value)
    }

    TSliderRow {
        visible: root.hasAudio
        label: qsTr("Atraso (sincronia com vídeo)")
        display: qsTr("%1 ms").arg(root.delayMs)
        from: 0
        to: 500
        stepSize: 10
        value: root.delayMs
        onMoved: value => root.form.setPart("audio", "delayMs", Math.round(value))
    }

    FormSection {
        visible: root.hasAudio
        Layout.fillWidth: true
        title: qsTr("Enviar para")
        info: qsTr("Saídas de áudio que recebem este input: M é o master; A, B e C são os buses auxiliares.")

        RowLayout {
            Layout.fillWidth: true
            spacing: 6

            // Etapa 4: o som dos inputs vai só ao Master; aos buses vão os canais do mixer
            // (Configurações › Áudio › Roteamento). Envio por input fica para depois.
            Repeater {
                model: ["M", "A", "B", "C"]

                TButton {
                    required property string modelData
                    Layout.fillWidth: true
                    Layout.preferredWidth: 1
                    implicitHeight: 36
                    text: modelData
                    enabled: false
                    Accessible.name: qsTr("Enviar para o bus %1").arg(modelData)
                }
            }
        }
    }

    FormSection {
        visible: root.hasAudio
        Layout.fillWidth: true
        title: qsTr("Efeitos")

        TSwitchRow {
            Layout.fillWidth: true
            title: qsTr("Noise gate")
            info: qsTr("Corta ruído abaixo de -45 dB")
            checked: root.form ? root.form.part("audio", "noiseGate", false) : false
            onToggled: checked => root.form.setPart("audio", "noiseGate", checked)
        }

        TSwitchRow {
            Layout.fillWidth: true
            title: qsTr("Compressor")
            info: qsTr("Razão 3:1, limiar -18 dB")
            checked: root.form ? root.form.part("audio", "compressor", false) : false
            onToggled: checked => root.form.setPart("audio", "compressor", checked)
        }

        // Etapa 4 (saídas, buses e monitoração): equalizador e solo ainda não existem no domínio.
        TSwitchRow {
            Layout.fillWidth: true
            title: qsTr("Equalizador")
            info: qsTr("10 bandas")
            enabled: false
            opacity: 0.45
        }

        TSwitchRow {
            Layout.fillWidth: true
            title: qsTr("Solo nos fones")
            info: qsTr("Ouvir só este input")
            enabled: false
            opacity: 0.45
        }
    }

}

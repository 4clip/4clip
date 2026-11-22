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
    readonly property bool equalizer: form ? form.part("audio", "equalizer", false) : false
    readonly property real eqLowDb: form ? form.part("audio", "eqLowDb", 0) : 0
    readonly property real eqMidDb: form ? form.part("audio", "eqMidDb", 0) : 0
    readonly property real eqHighDb: form ? form.part("audio", "eqHighDb", 0) : 0
    // Solo nos fones: não passa pelo rascunho (vale na hora; "Cancelar" não desfaz).
    readonly property bool soloPossible: App.headphonesSolo.available && !!form && form.inputId >= 0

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

        TSwitchRow {
            Layout.fillWidth: true
            title: qsTr("Equalizador")
            // O mockup pede 10 bandas; a libobs só tem o equalizador de 3 (basic_eq_filter).
            info: qsTr("3 bandas: graves, médios e agudos")
            checked: root.equalizer
            onToggled: checked => root.form.setPart("audio", "equalizer", checked)
        }

        ColumnLayout {
            visible: root.equalizer
            Layout.fillWidth: true
            Layout.leftMargin: 12
            Layout.rightMargin: 12
            spacing: 12

            EqBand {
                label: qsTr("Graves")
                display: qsTr("%1 dB").arg(root.signed(root.eqLowDb, 1))
                value: root.eqLowDb
                onMoved: value => root.form.setPart("audio", "eqLowDb", value)
            }
            EqBand {
                label: qsTr("Médios")
                display: qsTr("%1 dB").arg(root.signed(root.eqMidDb, 1))
                value: root.eqMidDb
                onMoved: value => root.form.setPart("audio", "eqMidDb", value)
            }
            EqBand {
                label: qsTr("Agudos")
                display: qsTr("%1 dB").arg(root.signed(root.eqHighDb, 1))
                value: root.eqHighDb
                onMoved: value => root.form.setPart("audio", "eqHighDb", value)
            }
        }

        TSwitchRow {
            Layout.fillWidth: true
            title: qsTr("Solo nos fones")
            info: qsTr("Ouvir só este input")
            status: App.headphonesSolo.available ? "" : qsTr("Escolha a saída dos fones em Configurações › Áudio.")
            enabled: root.soloPossible
            opacity: enabled ? 1 : 0.45
            checked: !!root.form && App.headphonesSolo.input === root.form.inputId
            onToggled: checked => App.headphonesSolo.setSolo(root.form.inputId, checked)
        }
    }

    // Uma banda do equalizador, na faixa do basic_eq_filter (InputAudio::MinEqDb/MaxEqDb).
    component EqBand: TSliderRow {
        from: -20
        to: 20
        stepSize: 0.5
    }
}

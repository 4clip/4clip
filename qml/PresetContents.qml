import QtQuick
import QtQuick.Layouts

// "O que o preset guarda" no diálogo de salvar. Inputs, abas e mixer vão sempre; as
// outras partes entram no preset quando existirem no Take.
FormSection {
    id: section

    title: qsTr("O que o preset guarda")

    // Duas colunas, como no mockup: o "Empacotar mídias" logo abaixo continua à vista.
    GridLayout {
        Layout.fillWidth: true
        columns: 2
        columnSpacing: 8
        rowSpacing: 8

        TSwitchRow {
            Layout.fillWidth: true
            Layout.preferredWidth: 1
            title: qsTr("Inputs e configurações")
            info: qsTr("Inputs, cores, posição, áudio, camadas e gatilhos. Sempre incluído.")
            checked: true
            enabled: false
        }
        TSwitchRow {
            Layout.fillWidth: true
            Layout.preferredWidth: 1
            title: qsTr("Abas e mixer de áudio")
            info: qsTr("Abas de inputs e canais do mixer. Sempre incluído.")
            checked: true
            enabled: false
        }
        // Etapa 4 (transmissão, atalhos, multiview) e etapa 5 (webhooks): entram no preset
        // junto com as telas deles.
        TSwitchRow {
            Layout.fillWidth: true
            Layout.preferredWidth: 1
            title: qsTr("Transmissão e destinos")
            enabled: false
            opacity: 0.45
        }
        TSwitchRow {
            Layout.fillWidth: true
            Layout.preferredWidth: 1
            title: qsTr("Atalhos")
            enabled: false
            opacity: 0.45
        }
        TSwitchRow {
            Layout.fillWidth: true
            Layout.preferredWidth: 1
            title: qsTr("Layout do multiview")
            enabled: false
            opacity: 0.45
        }
    }
}

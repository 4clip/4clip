import QtQuick
import QtQuick.Layouts

// "O que o preset guarda" no diálogo de salvar. Inputs, abas e mixer vão sempre; transmissão,
// atalhos e multiview são escolha do operador. O diálogo lê `parts` só na hora de salvar
// (Cancelar não muda nada) e preenche com `load` ao abrir.
FormSection {
    id: section

    property bool streaming: true
    property bool shortcuts: true
    property bool outputs: true
    // Mesmos nomes de App.presets.parts (PresetParts no C++).
    readonly property list<string> parts: {
        const list = []
        if (streaming)
            list.push("streaming")
        if (shortcuts)
            list.push("shortcuts")
        if (outputs)
            list.push("outputs")
        return list
    }

    function load(names) {
        streaming = names.indexOf("streaming") >= 0
        shortcuts = names.indexOf("shortcuts") >= 0
        outputs = names.indexOf("outputs") >= 0
    }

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
        TSwitchRow {
            Layout.fillWidth: true
            Layout.preferredWidth: 1
            title: qsTr("Transmissão e destinos")
            info: qsTr("Destinos, qualidade, encoder e áudio. Desligado, quem abrir o preset começa sem destinos.")
            checked: section.streaming
            onToggled: on => section.streaming = on
        }
        TSwitchRow {
            Layout.fillWidth: true
            Layout.preferredWidth: 1
            title: qsTr("Atalhos")
            info: qsTr("Atalhos marcados como só deste preset. Os gerais ficam neste computador.")
            checked: section.shortcuts
            onToggled: on => section.shortcuts = on
        }
        TSwitchRow {
            Layout.fillWidth: true
            Layout.preferredWidth: 1
            title: qsTr("Layout do multiview")
            info: qsTr("Layout e quadros do multiview e as saídas externas (telão, NDI).")
            checked: section.outputs
            onToggled: on => section.outputs = on
        }
        // Etapa 5: os webhooks do mockup entram aqui quando forem para o preset.
    }

    // Como no mockup, logo abaixo das partes, enquanto a transmissão vai no preset.
    Text {
        Layout.fillWidth: true
        visible: section.streaming
        text: qsTr("As chaves de transmissão não vão no preset: ficam guardadas no cofre deste computador.")
        color: Theme.textSecondary
        font.family: Theme.sans
        font.pixelSize: 12
        wrapMode: Text.WordWrap
    }
}

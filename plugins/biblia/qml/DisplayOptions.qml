pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Layouts
import FourclipUi

// "EXIBIÇÃO" do mockup AddBible: modelo, lugar da referência e as três chaves. Lê `style` (o
// DisplayStyle do plugin em mapa: model, reference, split, oneVerse, showVersion) e devolve uma
// cópia alterada em `edited`; quem usa grava (formulário: settings.state; aba: hub.setInputStyle).
FormSection {
    id: root

    property var style: ({})
    signal edited(var updated)

    // Padrões do mockup (os mesmos do DisplayStyle no C++).
    readonly property string model: style.model || "lower"
    readonly property string reference: style.reference || "top"
    readonly property bool split: style.split !== undefined ? style.split : true
    readonly property bool oneVerse: style.oneVerse !== undefined ? style.oneVerse : true
    readonly property bool showVersion: style.showVersion === true

    function change(key, value) {
        const copy = { model: root.model, reference: root.reference, split: root.split,
                       oneVerse: root.oneVerse, showVersion: root.showVersion }
        copy[key] = value
        root.edited(copy)
    }

    title: qsTr("Exibição")

    component OptionLabel: Text {
        color: Theme.textSecondary
        font.family: Theme.sans
        font.pixelSize: 12
        font.weight: Font.DemiBold
    }

    OptionLabel { text: qsTr("Modelo") }
    ChoiceRow {
        Layout.fillWidth: true
        options: [{ id: "full", name: qsTr("Tela cheia") }, { id: "lower", name: qsTr("Lower third") },
                  { id: "camera", name: qsTr("Sobre a câmera") }]
        current: root.model
        onChosen: id => root.change("model", id)
    }

    OptionLabel { text: qsTr("Referência") }
    ChoiceRow {
        Layout.fillWidth: true
        options: [{ id: "top", name: qsTr("No topo") }, { id: "bottom", name: qsTr("No rodapé") }]
        current: root.reference
        onChosen: id => root.change("reference", id)
    }

    TSwitchRow {
        Layout.fillWidth: true
        title: qsTr("Dividir versículos longos automaticamente")
        status: qsTr("Textos com mais de 3 linhas viram mais de uma tela, sem cortar palavras")
        checked: root.split
        onToggled: on => root.change("split", on)
    }
    TSwitchRow {
        Layout.fillWidth: true
        title: qsTr("Um versículo por tela")
        status: qsTr("Desligado: mostra o trecho inteiro de uma vez, se couber")
        checked: root.oneVerse
        onToggled: on => root.change("oneVerse", on)
    }
    TSwitchRow {
        Layout.fillWidth: true
        title: qsTr("Mostrar a versão junto da referência")
        status: qsTr("Ex.: Salmos 23:1 · BPM")
        checked: root.showVersion
        onToggled: on => root.change("showVersion", on)
    }
}

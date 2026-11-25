pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import FourclipUi

// "BUSCAR" do mockup AddBible: por referência ("Sl 23.1-3", "Jo 3:16"; o BiblePicker entende e
// encaixa) ou por palavra (VerseFinder, na versão escolhida, sem internet). Clicar num resultado
// leva o seletor até ele e volta para "Por referência", como no mockup.
FormSection {
    id: root

    required property var picker
    required property var finder
    property string mode: "reference"
    // O erro some ao digitar de novo (mockup); o BiblePicker só o limpa quando a seleção muda.
    property bool showError: false

    function go() {
        root.showError = !root.picker.goTo(referenceField.text)
    }
    function open(passage) {
        if (!passage.book)
            return
        root.picker.bookCode = passage.book
        root.picker.chapter = passage.chapter
        root.picker.start = passage.start
        root.picker.end = passage.end
        root.mode = "reference"
    }
    function countText() {
        if (root.finder.hasMore)
            return qsTr("Mais de %1 resultados na versão selecionada · refine a busca").arg(root.finder.count)
        if (root.finder.count === 0)
            return qsTr("Nenhum resultado na versão selecionada")
        if (root.finder.count === 1)
            return qsTr("1 resultado na versão selecionada · clique para abrir")
        return qsTr("%1 resultados na versão selecionada · clique para abrir").arg(root.finder.count)
    }

    title: qsTr("Buscar")

    ChoiceRow {
        Layout.fillWidth: true
        options: [{ id: "reference", name: qsTr("Por referência") }, { id: "word", name: qsTr("Por palavra") }]
        current: root.mode
        onChosen: id => root.mode = id
    }

    RowLayout {
        Layout.fillWidth: true
        visible: root.mode === "reference"
        spacing: 8

        TTextField {
            id: referenceField
            Layout.fillWidth: true
            mono: true
            placeholderText: qsTr("Sl 23.1-3")
            Accessible.name: qsTr("Referência")
            onTextEdited: root.showError = false
            onAccepted: root.go()
            background: Rectangle {
                radius: 7
                color: Theme.field
                border.color: root.showError ? Theme.dangerBorder
                                             : (referenceField.activeFocus ? Theme.accentText : Theme.fieldBorder)
                border.width: referenceField.activeFocus || root.showError ? 2 : 1
            }
        }
        TButton {
            implicitHeight: 36
            enabled: referenceField.text.trim().length > 0
            text: qsTr("Ir")
            onClicked: root.go()
        }
    }
    Text {
        Layout.fillWidth: true
        visible: root.mode === "reference"
        text: root.showError ? qsTr("Não entendi essa referência. Tente “Livro capítulo.versículo”, ex.: Rm 8.28.")
                             : (root.picker.referenceHint || qsTr("Abreviações aceitas: Sl, Jo, Is, Rm, Mt, 1Co…"))
        color: root.showError ? Theme.dangerText : Theme.textSecondary
        font.family: Theme.sans
        font.pixelSize: 12
        wrapMode: Text.WordWrap
    }

    TTextField {
        Layout.fillWidth: true
        visible: root.mode === "word"
        placeholderText: qsTr("Palavra ou expressão")
        Accessible.name: qsTr("Palavra ou expressão")
        text: root.finder.query
        onTextEdited: root.finder.query = text
    }
    Text {
        Layout.fillWidth: true
        visible: root.mode === "word" && root.finder.query.trim().length > 0
        text: root.countText()
        color: Theme.textSecondary
        font.family: Theme.sans
        font.pixelSize: 12
        wrapMode: Text.WordWrap
    }
    ListView {
        id: results
        Layout.fillWidth: true
        Layout.preferredHeight: Math.min(contentHeight, 240)
        visible: root.mode === "word" && count > 0
        clip: true
        spacing: 4
        model: root.finder.results
        boundsBehavior: Flickable.StopAtBounds
        ScrollBar.vertical: ScrollBar {}

        delegate: TButton {
            required property int index
            required property string reference
            // "text" é também propriedade do botão: o trecho vem pelo `model`.
            required property var model
            width: results.width
            implicitHeight: 44
            alignLeft: true
            text: reference
            subtitle: model.text
            onClicked: root.open(root.finder.passageAt(index))
        }
    }
}

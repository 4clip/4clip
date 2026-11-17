import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

// Formulário de inputs de texto: título, hinário e bíblia.
FormSection {
    id: root

    property InputDraftState form
    property int kind: InputKind.Title

    title: qsTr("Texto na tela")

    Text {
        visible: root.kind !== InputKind.Title
        Layout.fillWidth: true
        text: qsTr("Por enquanto o texto é digitado aqui. A busca no Meu Hinário e na Bíblia entra na etapa 6.")
        color: Theme.textSecondary
        font.family: Theme.sans
        font.pixelSize: 12
        wrapMode: Text.WordWrap
    }

    FormField {
        Layout.fillWidth: true
        label: root.kind === InputKind.Hymnal ? qsTr("Hino e estrofe")
             : root.kind === InputKind.Bible ? qsTr("Referência") : qsTr("Título")
        TTextField {
            Layout.fillWidth: true
            placeholderText: root.kind === InputKind.Bible ? qsTr("Ex.: SALMO 23 · 1")
                           : root.kind === InputKind.Hymnal ? qsTr("Ex.: HINO 15 · ESTROFE 1") : ""
            text: root.form.value("slideTitle", "")
            onTextEdited: root.form.set("slideTitle", text)
        }
    }

    FormField {
        Layout.fillWidth: true
        label: root.kind === InputKind.Hymnal ? qsTr("Letra")
             : root.kind === InputKind.Bible ? qsTr("Versículo") : qsTr("Texto")

        TextArea {
            id: body
            Layout.fillWidth: true
            Layout.preferredHeight: 120
            text: root.form.value("slideText", "")
            color: Theme.text
            font.family: Theme.sans
            font.pixelSize: 13
            wrapMode: TextEdit.Wrap
            selectByMouse: true
            selectionColor: Theme.accent
            onTextChanged: if (activeFocus) root.form.set("slideText", text)
            background: Rectangle {
                radius: 7
                color: Theme.field
                border.color: body.activeFocus ? Theme.accentText : Theme.fieldBorder
                border.width: body.activeFocus ? 2 : 1
            }
        }
    }
}

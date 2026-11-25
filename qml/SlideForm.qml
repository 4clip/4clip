import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

// Formulário do input de texto (Título e lower third): modelo, título e texto desenhados pelo 4clip.
FormSection {
    id: root

    property InputDraftState form

    title: qsTr("Texto na tela")
    sourceField: titleField

    SlideLayoutChoice {
        Layout.fillWidth: true
        form: root.form
    }

    FormField {
        Layout.fillWidth: true
        label: qsTr("Título")
        TTextField {
            id: titleField
            Layout.fillWidth: true
            placeholderText: qsTr("Nome do pregador")
            text: root.form.value("slideTitle", "")
            onTextEdited: root.form.set("slideTitle", text)
        }
    }

    FormField {
        Layout.fillWidth: true
        label: qsTr("Texto")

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

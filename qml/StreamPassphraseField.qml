import QtQuick
import QtQuick.Layouts

// Senha (passphrase) do SRT. Vai no rascunho como "passphrase" e o C++ a guarda no Keychain;
// a senha guardada nunca volta para a tela (o rascunho só diz "hasPassphrase").
FormField {
    id: field

    property InputDraftState form
    readonly property bool saved: form.value("hasPassphrase", false)
    readonly property bool typed: form.value("passphrase", undefined) !== undefined

    label: qsTr("Senha (passphrase)")
    info: qsTr("Opcional. De 10 a 79 caracteres, igual nos dois lados. Fica no Keychain deste Mac, nunca no preset.")
    status: field.saved && !field.typed ? qsTr("Senha guardada no Keychain. Digite outra para trocar.")
          : field.typed && field.form.value("passphrase", "").length === 0 && field.saved
            ? qsTr("A senha será apagada.") : ""

    RowLayout {
        Layout.fillWidth: true
        spacing: 8

        TTextField {
            id: input
            Layout.fillWidth: true
            mono: true
            echoMode: show.checked ? TextInput.Normal : TextInput.Password
            placeholderText: field.saved ? "••••••••••••" : qsTr("Sem senha")
            Accessible.name: qsTr("Senha do SRT")
            onTextEdited: field.form.set("passphrase", text)
        }
        TButton {
            id: show
            implicitHeight: 36
            checkable: true
            text: checked ? qsTr("Ocultar") : qsTr("Mostrar")
            enabled: input.text.length > 0
        }
        TButton {
            implicitHeight: 36
            text: qsTr("Apagar")
            visible: field.saved
            onClicked: {
                input.text = ""
                field.form.set("passphrase", "")
            }
        }
    }
}

import QtQuick
import QtQuick.Layouts

// Chave de transmissão: digitada aqui e guardada no Keychain ao terminar a edição. A
// chave guardada nunca é lida de volta para a tela (não aparece numa transmissão).
FormField {
    id: field

    property string destinationId
    property bool hasKey: false
    property string service

    label: qsTr("Chave de transmissão")
    info: field.service === "youtube"
          ? qsTr("No YouTube Studio: Transmitir ao vivo › Chave da transmissão. Nunca mostre a chave na tela durante a transmissão.")
          : field.service === "facebook"
            ? qsTr("No Estúdio ao Vivo do Facebook: Usar chave de transmissão. Nunca mostre a chave na tela durante a transmissão.")
            : qsTr("A plataforma de transmissão informa a chave. Nunca mostre a chave na tela durante a transmissão.")
    status: field.hasKey ? qsTr("Chave guardada no Keychain deste Mac. Digite outra para trocar.") : ""

    RowLayout {
        Layout.fillWidth: true
        spacing: 8

        TTextField {
            id: keyInput
            Layout.fillWidth: true
            mono: true
            echoMode: showKey.checked ? TextInput.Normal : TextInput.Password
            placeholderText: field.hasKey ? "••••••••••••••••" : qsTr("Cole a chave aqui")
            Accessible.name: qsTr("Chave de transmissão")
            onEditingFinished: {
                if (text.length > 0) {
                    App.streaming.setKey(field.destinationId, text)
                    text = ""
                }
            }
        }
        TButton {
            id: showKey
            implicitHeight: 36
            checkable: true
            text: checked ? qsTr("Ocultar") : qsTr("Mostrar")
            enabled: keyInput.text.length > 0
        }
        TButton {
            implicitHeight: 36
            text: qsTr("Apagar")
            visible: field.hasKey
            onClicked: App.streaming.setKey(field.destinationId, "")
        }
    }
}

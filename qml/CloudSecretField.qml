import QtQuick
import QtQuick.Layouts

import FourclipUi

// Segredo da chave de acesso do S3: digitado aqui e guardado no cofre do sistema (Keychain no
// macOS) ao terminar a edição. O segredo guardado nunca volta para a tela.
FormField {
    id: field

    required property CloudSettingsController cloud
    // O cofre recusou o último segredo (estado da tela até a próxima tentativa).
    property bool refused: false

    label: qsTr("Segredo da chave")
    info: qsTr("Fica guardado no cofre do sistema deste computador, nunca no preset nem nas configurações.")
    status: field.refused ? qsTr("O cofre do sistema não guardou o segredo. Tente de novo.")
          : field.cloud.hasS3Secret ? qsTr("Segredo guardado neste computador. Digite outro para trocar.") : ""
    statusIsWarning: field.refused

    function save(secret) {
        field.refused = !field.cloud.saveS3Secret(secret)
    }

    RowLayout {
        Layout.fillWidth: true
        spacing: 8

        TTextField {
            id: secretInput
            Layout.fillWidth: true
            mono: true
            echoMode: showSecret.checked ? TextInput.Normal : TextInput.Password
            placeholderText: field.cloud.hasS3Secret ? "••••••••••••••••" : qsTr("Cole o segredo aqui")
            Accessible.name: qsTr("Segredo da chave")
            onEditingFinished: {
                if (text.length > 0) {
                    field.save(text)
                    text = ""
                    showSecret.checked = false // o próximo segredo começa escondido
                }
            }
        }
        TButton {
            id: showSecret
            implicitHeight: 36
            checkable: true
            text: checked ? qsTr("Ocultar") : qsTr("Mostrar")
            enabled: secretInput.text.length > 0
        }
        TButton {
            implicitHeight: 36
            text: qsTr("Apagar")
            visible: field.cloud.hasS3Secret
            onClicked: field.save("")
        }
    }
}

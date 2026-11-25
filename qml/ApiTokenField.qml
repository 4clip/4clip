import QtQuick
import QtQuick.Layouts

import FourclipUi

// Token de acesso principal: mascarado por padrão; o inteiro só sai do App.api ao mostrar ou
// copiar (o ApiToken lê o Keychain ao abrir o app). Antes do primeiro servidor ligar não há
// token: Mostrar e Copiar ficam desligados. "Gerar novo" troca o token e derruba os clientes.
FormField {
    id: field

    required property ApiController api
    property bool revealed: false
    property string fullToken: ""
    property bool regenerated: false

    label: qsTr("Token de acesso principal")
    status: regenerated ? qsTr("Token trocado. Os aparelhos que usavam o principal saíram e precisam do token novo.")
                        : qsTr("Quem tiver este token controla tudo. Não compartilhe em grupos.")
    statusIsWarning: regenerated

    function reveal() {
        fullToken = api.token()
        revealed = true
    }

    function hide() {
        fullToken = ""
        revealed = false
    }

    Connections {
        target: field.api
        function onTokenChanged() {
            if (field.revealed)
                field.fullToken = field.api.token()
        }
    }

    RowLayout {
        Layout.fillWidth: true
        spacing: 8

        TTextField {
            Layout.fillWidth: true
            implicitHeight: 38
            mono: true
            readOnly: true
            text: field.revealed ? field.fullToken : field.api.maskedToken
            placeholderText: qsTr("Criado ao ligar")
            Accessible.name: qsTr("Token de acesso")
        }
        TButton {
            implicitHeight: 38
            enabled: field.api.maskedToken.length > 0
            text: field.revealed ? qsTr("Ocultar") : qsTr("Mostrar")
            Accessible.name: field.revealed ? qsTr("Ocultar token") : qsTr("Mostrar token")
            onClicked: field.revealed ? field.hide() : field.reveal()
        }
        CopyButton {
            implicitHeight: 38
            enabled: field.api.maskedToken.length > 0
            what: qsTr("token")
            textToCopy: () => field.api.token()
        }
        TButton {
            implicitHeight: 38
            text: qsTr("Gerar novo")
            Accessible.name: qsTr("Gerar novo token")
            onClicked: {
                field.api.regenerateToken()
                field.regenerated = true
                field.reveal()
            }
        }
    }
}

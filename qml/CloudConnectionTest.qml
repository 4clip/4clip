import QtQuick
import QtQuick.Layouts

import FourclipUi

// "Testar conexão": confere o destino escolhido (credenciais, balde ou pasta) sem enviar nada
// de gravação. A resposta chega por App.cloudSettings.connectionTested; aqui só fica a última,
// que some quando o destino muda.
RowLayout {
    id: test

    required property CloudSettingsController cloud
    // Última resposta (texto do C++, já traduzido) e se deu certo.
    property string result: ""
    property bool ok: false

    spacing: 12

    Connections {
        target: test.cloud
        function onConnectionTested(ok, message) {
            test.ok = ok
            test.result = message
        }
        function onDestinationChanged() { test.result = "" }
    }

    TButton {
        implicitHeight: 36
        text: test.cloud.testing ? qsTr("Testando…") : qsTr("Testar conexão")
        // Drive sem client ID nesta versão: não há o que testar (o motivo aparece na conta).
        enabled: !test.cloud.testing && (test.cloud.settings.destination !== "drive" || test.cloud.google.available)
        onClicked: {
            // O botão não pega foco no clique: tirar o foco do campo em edição confirma o valor
            // digitado (editingFinished) antes do teste.
            forceActiveFocus()
            test.result = ""
            test.cloud.testConnection()
        }
    }

    Text {
        Layout.fillWidth: true
        visible: test.result.length > 0
        text: test.ok ? qsTr("✓ %1").arg(test.result) : test.result
        color: test.ok ? Theme.success : Theme.dangerText
        font.family: Theme.sans
        font.pixelSize: 12
        wrapMode: Text.WordWrap
        Accessible.role: Accessible.StaticText
        Accessible.name: test.result
    }
}

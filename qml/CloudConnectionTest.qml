import QtQuick
import QtQuick.Layouts

import TakeUi

// "Testar conexão": confere o destino escolhido (credenciais, balde ou pasta) sem enviar nada
// de gravação. A resposta chega por App.cloudUpload.connectionTested; aqui só fica a última.
RowLayout {
    id: test

    required property CloudUploadController cloud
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
        function onSettingsChanged() { test.result = "" }
    }

    TButton {
        implicitHeight: 36
        text: test.cloud.testing ? qsTr("Testando…") : qsTr("Testar conexão")
        enabled: !test.cloud.testing
        onClicked: {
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

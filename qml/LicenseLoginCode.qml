import QtQuick
import QtQuick.Layouts

// Código do login no navegador: o operador confere se é o mesmo que aparece na página.
ColumnLayout {
    id: code

    readonly property var login: App.license.login

    spacing: 10

    Text {
        Layout.fillWidth: true
        text: qsTr("Abrimos o navegador. Confirme este código lá:")
        color: Theme.textSecondary
        font.family: Theme.sans
        font.pixelSize: 13
        wrapMode: Text.WordWrap
    }
    Text {
        text: code.login.userCode
        color: Theme.text
        font.family: Theme.mono
        font.pixelSize: 28
        font.letterSpacing: 4
        Accessible.name: qsTr("Código de login: %1").arg(code.login.userCode)
    }
    RowLayout {
        spacing: 10
        TButton {
            text: qsTr("Abrir o navegador de novo")
            onClicked: Qt.openUrlExternally(code.login.verificationUrl)
        }
        TButton {
            text: qsTr("Cancelar")
            onClicked: code.login.cancel()
        }
    }
}

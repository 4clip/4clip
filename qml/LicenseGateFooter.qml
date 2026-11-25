import QtQuick
import QtQuick.Layouts

// Rodapé da tela de assinatura: conta, computador, sair e fechar o 4clip.
ColumnLayout {
    id: footer

    readonly property var license: App.license

    spacing: 10

    Rectangle { Layout.fillWidth: true; Layout.preferredHeight: 1; color: Theme.panelBorder }

    RowLayout {
        Layout.fillWidth: true
        spacing: 10

        Text {
            Layout.fillWidth: true
            text: footer.license.signedIn && footer.license.accountEmail.length > 0
                  ? qsTr("%1 · %2").arg(footer.license.accountEmail).arg(footer.license.computerName)
                  : footer.license.computerName
            color: Theme.textSecondary
            font.family: Theme.sans
            font.pixelSize: 12
            elide: Text.ElideRight
        }
        TButton {
            visible: footer.license.signedIn
            implicitHeight: 36
            text: qsTr("Sair da conta")
            onClicked: footer.license.signOut()
        }
        TButton {
            implicitHeight: 36
            text: qsTr("Fechar o 4clip")
            onClicked: Qt.quit()
        }
    }
}

import QtQuick
import QtQuick.Layouts

import FourclipUi

// "Contas conectadas": a conta do Google usada pelo Drive. Conectar abre o navegador na tela de
// consentimento do Google; a resposta volta para o 4clip sozinha.
Rectangle {
    id: row

    required property GoogleAccountController google
    // Falha da última tentativa (texto do C++, já traduzido); some ao tentar de novo.
    property string failure: ""

    implicitHeight: Math.max(56, content.implicitHeight + 20)
    radius: Theme.radiusControl
    color: Theme.panel
    border.color: Theme.cardBorder

    Connections {
        target: row.google
        function onFailed(message) { row.failure = message }
        function onConnectingChanged() {
            if (row.google.connecting)
                row.failure = ""
        }
        // A lista de pastas chegou (ou uma pasta foi criada): a falha anterior já passou.
        function onFoldersChanged() { row.failure = "" }
        function onFolderCreated() { row.failure = "" }
    }

    RowLayout {
        id: content
        anchors.fill: parent
        anchors.leftMargin: 12
        anchors.rightMargin: 12
        spacing: 12

        ColumnLayout {
            Layout.fillWidth: true
            spacing: 2
            Text {
                text: qsTr("Conta do Google")
                color: Theme.text
                font.family: Theme.sans
                font.pixelSize: 13
                font.weight: Font.DemiBold
            }
            Text {
                Layout.fillWidth: true
                text: !row.google.available ? row.google.unavailableReason
                    : row.failure.length > 0 ? row.failure
                    : row.google.connecting ? qsTr("Termine a conexão no navegador…")
                    : row.google.connected ? qsTr("Conectada. O 4clip só vê as pastas que ele mesmo criou.")
                                           : qsTr("Não conectada.")
                color: row.failure.length > 0 || !row.google.available ? Theme.warningText
                     : row.google.connected ? Theme.success : Theme.textSecondary
                font.family: Theme.sans
                font.pixelSize: 12
                wrapMode: Text.WordWrap
            }
        }

        TButton {
            implicitHeight: 36
            visible: !row.google.connected && !row.google.connecting
            enabled: row.google.available
            text: qsTr("Conectar conta do Google")
            fill: Theme.primary
            stroke: Theme.primary
            ink: Theme.textOnPrimary
            onClicked: row.google.connectAccount()
        }
        TButton {
            implicitHeight: 36
            visible: row.google.connecting
            text: qsTr("Cancelar")
            onClicked: row.google.cancelConnect()
        }
        TButton {
            implicitHeight: 36
            visible: row.google.connected
            text: qsTr("Desconectar")
            onClicked: row.google.disconnectAccount()
        }
    }
}

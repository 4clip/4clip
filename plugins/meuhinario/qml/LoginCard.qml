pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Layouts
import FourclipUi

// Entrar no Meu Hinário pelo navegador, com um código (o 4clip nunca vê a senha). "Entrar" abre o
// navegador sozinho, já na página de autorização com o código; o código fica aqui para conferir.
Rectangle {
    id: card

    required property var account
    readonly property var login: account.login
    // DeviceLogin::State: 0 Idle, 1 Requesting, 2 WaitingApproval, 3 Approved, 4 Denied, 5 Expired, 6 Failed
    readonly property bool waiting: login.state === 1 || login.state === 2

    implicitHeight: column.implicitHeight + 32
    radius: Theme.radiusCard
    color: Theme.card
    border.color: Theme.cardBorder

    ColumnLayout {
        id: column
        x: 16
        y: 16
        width: parent.width - 32
        spacing: 12

        Text {
            Layout.fillWidth: true
            text: qsTr("Entre na sua conta do Meu Hinário (gratuita) para usar os hinos e as configurações de apresentação. Funciona com e-mail e senha ou com o login do Google: você confirma no navegador.")
            color: Theme.textSecondary
            font.family: Theme.sans
            font.pixelSize: 13
            wrapMode: Text.WordWrap
        }

        RowLayout {
            visible: card.login.state === 2
            Layout.fillWidth: true
            spacing: 16

            ColumnLayout {
                spacing: 4
                Text {
                    text: qsTr("CÓDIGO")
                    color: Theme.textSecondary
                    font.family: Theme.sans
                    font.pixelSize: 11
                    font.weight: Font.Bold
                    font.letterSpacing: 1.2
                }
                Text {
                    text: card.login.userCode
                    color: Theme.text
                    font.family: Theme.mono
                    font.pixelSize: 30
                    font.weight: Font.DemiBold
                    font.letterSpacing: 4
                }
            }
            ColumnLayout {
                Layout.fillWidth: true
                spacing: 4
                Text {
                    text: qsTr("NO NAVEGADOR")
                    color: Theme.textSecondary
                    font.family: Theme.sans
                    font.pixelSize: 11
                    font.weight: Font.Bold
                    font.letterSpacing: 1.2
                }
                Text {
                    Layout.fillWidth: true
                    text: card.login.verificationUri
                    color: Theme.accentTextStrong
                    font.family: Theme.mono
                    font.pixelSize: 14
                    elide: Text.ElideRight
                }
            }
        }

        Text {
            Layout.fillWidth: true
            visible: card.waiting
            text: card.login.state === 1
                  ? qsTr("Abrindo o Meu Hinário no navegador…")
                  : qsTr("Abrimos o Meu Hinário no navegador. Confira se o código é o mesmo e clique em Autorizar; o 4clip continua sozinho.")
            color: Theme.textSecondary
            font.family: Theme.sans
            font.pixelSize: 12
            wrapMode: Text.WordWrap
        }

        Text {
            Layout.fillWidth: true
            visible: card.login.errorText.length > 0
            text: card.login.errorText
            color: Theme.dangerText
            font.family: Theme.sans
            font.pixelSize: 12
            wrapMode: Text.WordWrap
        }

        RowLayout {
            spacing: 8

            TButton {
                visible: !card.waiting
                text: qsTr("Entrar no Meu Hinário")
                fill: Theme.primary
                stroke: Theme.primary
                ink: Theme.textOnPrimary
                onClicked: card.account.startLogin()
            }
            TButton {
                visible: card.login.state === 2
                text: qsTr("Abrir de novo no navegador")
                onClicked: card.account.openVerificationPage()
            }
            TButton {
                visible: card.waiting
                text: qsTr("Cancelar")
                onClicked: card.account.cancelLogin()
            }
        }
    }
}

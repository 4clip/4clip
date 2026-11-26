import QtQuick
import QtQuick.Layouts

// Configurações › Assinatura (mockup License): situação, conta e este computador.
ColumnLayout {
    id: page

    readonly property var license: App.license

    spacing: 16

    LicenseTexts { id: texts }

    SettingsPageHeader {
        Layout.fillWidth: true
        title: qsTr("Assinatura")
        description: page.license.enabled
                     ? qsTr("Conta, plano e o computador onde o 4clip está ativo.")
                     : qsTr("Este 4clip foi compilado do código-fonte e não confere assinatura.")
    }

    SettingsCard {
        Layout.fillWidth: true
        visible: page.license.enabled
        title: qsTr("Situação")

        Text {
            Layout.fillWidth: true
            text: texts.statusTitle
            color: Theme.text
            font.family: Theme.sans
            font.pixelSize: 16
            font.weight: Font.DemiBold
        }
        Text {
            Layout.fillWidth: true
            visible: text.length > 0
            text: texts.statusDetail
            color: Theme.textSecondary
            font.family: Theme.sans
            font.pixelSize: 12
            wrapMode: Text.WordWrap
        }
        WarningNote {
            Layout.fillWidth: true
            visible: text.length > 0
            text: texts.problemText
        }
        RowLayout {
            spacing: 10
            TButton {
                text: page.license.renews ? qsTr("Gerenciar no navegador") : qsTr("Assinar no navegador")
                onClicked: page.license.openSubscription()
            }
            TButton {
                visible: page.license.signedIn
                text: page.license.busy ? qsTr("Verificando…") : qsTr("Verificar agora")
                enabled: !page.license.busy
                onClicked: page.license.verifyNow()
            }
        }
    }

    SettingsCard {
        Layout.fillWidth: true
        visible: page.license.enabled
        title: qsTr("Conta e computador")
        description: qsTr("A assinatura vale para um computador. Para trocar, libere este e entre com a conta no outro.")

        Text {
            Layout.fillWidth: true
            text: page.license.signedIn ? page.license.accountEmail : qsTr("Nenhuma conta neste computador.")
            color: Theme.text
            font.family: Theme.sans
            font.pixelSize: 13
        }
        Text {
            Layout.fillWidth: true
            text: qsTr("Este computador: %1").arg(page.license.computerName)
            color: Theme.textSecondary
            font.family: Theme.sans
            font.pixelSize: 12
        }
        RowLayout {
            spacing: 10
            visible: page.license.signedIn
            TButton {
                text: qsTr("Liberar este computador")
                enabled: !page.license.busy
                onClicked: confirmRelease.open()
            }
            TButton {
                text: qsTr("Sair da conta")
                onClicked: page.license.signOut()
            }
        }
        TButton {
            visible: !page.license.signedIn
            text: page.license.login.state === AccountLogin.Expired || page.license.login.state === AccountLogin.LinkExpired
                  ? qsTr("Gerar novo código") : qsTr("Entrar no navegador")
            onClicked: page.license.signIn()
        }
        LicenseLoginCode {
            Layout.fillWidth: true
            visible: page.license.login.state === AccountLogin.WaitingApproval
        }

        Text {
            Layout.fillWidth: true
            visible: text.length > 0
            text: texts.loginStatus
            color: Theme.textSecondary
            font.family: Theme.sans
            font.pixelSize: 13
            wrapMode: Text.WordWrap
        }
        WarningNote {
            Layout.fillWidth: true
            visible: text.length > 0
            text: texts.loginProblem
        }
    }

    ConfirmDialog {
        id: confirmRelease
        title: qsTr("Liberar este computador?")
        message: qsTr("O 4clip continua aberto agora, mas na próxima abertura vai pedir para entrar de novo. Use para ativar a assinatura em outro computador.")
        confirmText: qsTr("Liberar")
        onConfirmed: page.license.releaseThisComputer()
    }
}

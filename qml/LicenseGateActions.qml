import QtQuick

// Botões da tela de assinatura para cada motivo do bloqueio.
Flow {
    id: actions

    property bool wantsPayment: false
    readonly property var license: App.license
    readonly property int reason: license.lockReason
    readonly property bool codeExpired: license.login.state === AccountLogin.Expired
                                        || license.login.state === AccountLogin.LinkExpired

    spacing: 10

    TButton {
        visible: actions.reason === LicenseController.LockReason.SignIn
        // Código vencido: o mesmo botão pede outro código (nunca fica a tela sem saída).
        text: actions.codeExpired ? qsTr("Gerar novo código") : qsTr("Entrar no navegador")
        fill: Theme.primary
        stroke: Theme.primary
        ink: Theme.textOnPrimary
        enabled: actions.license.login.state !== AccountLogin.Requesting
        onClicked: actions.license.signIn()
    }
    TButton {
        visible: actions.wantsPayment
        text: qsTr("Assinar no navegador")
        fill: Theme.primary
        stroke: Theme.primary
        ink: Theme.textOnPrimary
        onClicked: actions.license.openSubscription()
    }
    TButton {
        visible: actions.reason === LicenseController.LockReason.OtherComputer
        text: qsTr("Usar neste computador")
        fill: Theme.primary
        stroke: Theme.primary
        ink: Theme.textOnPrimary
        enabled: !actions.license.busy
        onClicked: actions.license.useThisComputer()
    }
    TButton {
        visible: actions.reason !== LicenseController.LockReason.SignIn
        text: actions.wantsPayment ? qsTr("Já paguei, verificar") : qsTr("Tentar de novo")
        enabled: !actions.license.busy
        onClicked: actions.license.verifyNow()
    }
}

import QtQuick

// Textos da assinatura para o operador, montados a partir do estado do App.license. Só
// apresentação: quem decide o estado é o LicenseController.
QtObject {
    id: texts

    readonly property var license: App.license
    readonly property string untilText: license.until.getTime ? license.until.toLocaleDateString(Qt.locale(), Locale.LongFormat) : ""

    readonly property string lockTitle: {
        switch (license.lockReason) {
        case LicenseController.LockReason.SignIn: return qsTr("Entre na sua conta do 4clip")
        case LicenseController.LockReason.Activate: return qsTr("Ative este computador")
        case LicenseController.LockReason.Expired: return qsTr("A assinatura venceu")
        case LicenseController.LockReason.TrialUsed: return qsTr("O teste deste computador já foi usado")
        case LicenseController.LockReason.OtherComputer: return qsTr("A assinatura está em outro computador")
        case LicenseController.LockReason.NeedsInternet: return qsTr("Conecte à internet para continuar")
        default: return ""
        }
    }

    readonly property string lockMessage: {
        switch (license.lockReason) {
        case LicenseController.LockReason.SignIn:
            return qsTr("Os primeiros 15 dias são grátis, com tudo liberado. Entre pelo navegador ou crie a conta lá.")
        case LicenseController.LockReason.Activate:
            return qsTr("O 4clip precisa de internet uma vez para ativar este computador na sua conta.")
        case LicenseController.LockReason.Expired:
            return qsTr("Assine para continuar usando o 4clip neste computador. Seus presets continuam salvos.")
        case LicenseController.LockReason.TrialUsed:
            return qsTr("Outra conta já fez o teste grátis neste computador. Assine para continuar.")
        case LicenseController.LockReason.OtherComputer:
            return qsTr("A assinatura vale para um computador e está ativa em “%1”. Usar aqui libera o outro computador.").arg(license.otherComputer)
        case LicenseController.LockReason.NeedsInternet:
            return qsTr("Faz mais de 30 dias que o 4clip não fala com o servidor. Conecte à internet para renovar a licença.")
        default: return ""
        }
    }

    readonly property string warningText: {
        switch (license.warning) {
        case LicenseController.Warning.EndingSoon:
            return license.access === LicenseController.Access.Trial
                ? qsTr("O teste grátis acaba em %n dia(s).", "", license.daysLeft)
                : qsTr("A assinatura acaba em %n dia(s).", "", license.daysLeft)
        case LicenseController.Warning.PaymentPending:
            return qsTr("O último pagamento não foi confirmado. O 4clip funciona por mais %n dia(s).", "", license.daysLeft)
        case LicenseController.Warning.ConnectSoon:
            return qsTr("Conecte à internet em até %n dia(s) para renovar a licença.", "", license.daysLeft)
        default: return ""
        }
    }

    readonly property string statusTitle: {
        switch (license.access) {
        case LicenseController.Access.Trial: return qsTr("Teste grátis")
        case LicenseController.Access.Active:
            return license.plan === "annual" ? qsTr("Assinatura ativa · Anual") : qsTr("Assinatura ativa · Mensal")
        case LicenseController.Access.Grace: return qsTr("Pagamento pendente")
        case LicenseController.Access.Cancelled: return qsTr("Assinatura cancelada")
        case LicenseController.Access.Expired: return qsTr("Assinatura vencida")
        default: return license.signedIn ? qsTr("Ainda não ativado") : qsTr("Sem conta")
        }
    }

    readonly property string statusDetail: {
        switch (license.access) {
        case LicenseController.Access.Trial: return qsTr("O teste vai até %1.").arg(untilText)
        case LicenseController.Access.Active:
            return qsTr("Renova sozinha em %1. Funciona até 30 dias sem internet.").arg(untilText)
        case LicenseController.Access.Grace: return qsTr("Pague a fatura até %1 para não parar.").arg(untilText)
        case LicenseController.Access.Cancelled: return qsTr("Nada mais será cobrado. Funciona até %1.").arg(untilText)
        default: return ""
        }
    }

    readonly property string problemText: {
        switch (license.problem) {
        case LicenseController.Problem.Offline:
            return qsTr("Sem conexão com o servidor do 4clip. Confira a internet e tente de novo.")
        case LicenseController.Problem.ReleaseLimit:
            return qsTr("Você já trocou de computador 3 vezes em 30 dias. Dá para trocar de novo em %1.")
                .arg(license.nextReleaseAt.toLocaleDateString(Qt.locale(), Locale.LongFormat))
        default:
            return license.clockBehind ? qsTr("O relógio deste computador parece atrasado. Acerte a data e a hora.") : ""
        }
    }

    // Login da conta (código no navegador ou link "Abrir o 4clip" da conta).
    readonly property string loginStatus: license.login.state === AccountLogin.Requesting
                                          ? qsTr("Entrando na sua conta…") : ""

    readonly property string loginProblem: {
        switch (license.login.state) {
        case AccountLogin.LinkExpired:
            return qsTr("O link da conta venceu ou já foi usado. Na conta, clique em “Abrir o 4clip” de novo ou entre pelo navegador.")
        case AccountLogin.Expired:
            return qsTr("O código venceu antes da confirmação. Entre pelo navegador de novo.")
        case AccountLogin.Denied:
            return qsTr("O acesso foi recusado na conta.")
        case AccountLogin.Failed:
            return qsTr("Sem conexão com o servidor do 4clip. Confira a internet e tente de novo.")
        default:
            return ""
        }
    }
}

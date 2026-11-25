import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

// Tela de assinatura (mockup License): cobre o 4clip na abertura quando a assinatura não está em
// dia. Nunca aparece no meio do culto: App.license.locked só fica verdadeiro antes de o switcher
// abrir. Some sozinha quando a licença chega.
Popup {
    id: gate

    readonly property var license: App.license
    readonly property var login: license.login
    readonly property bool waitingCode: login.state === AccountLogin.WaitingApproval
    readonly property bool wantsPayment: license.lockReason === LicenseController.LockReason.Expired
                                         || license.lockReason === LicenseController.LockReason.TrialUsed

    visible: license.enabled && license.locked
    modal: true
    dim: true
    z: 1000
    padding: 28
    width: Math.min(460, (parent ? parent.width : 460) - 48)
    anchors.centerIn: Overlay.overlay
    closePolicy: Popup.NoAutoClose

    ModalTracker { watched: gate }
    Overlay.modal: Rectangle { color: Theme.window }

    LicenseTexts { id: texts }

    background: Rectangle {
        radius: Theme.radiusWindow
        color: Theme.panel
        border.color: Theme.panelBorder
    }

    contentItem: ColumnLayout {
        spacing: 14

        Text {
            text: "FOURCLIP"
            color: Theme.accentText
            font.family: Theme.sans
            font.pixelSize: 13
            font.weight: Font.Bold
            font.letterSpacing: 1.2
        }
        Text {
            Layout.fillWidth: true
            text: texts.lockTitle
            color: Theme.text
            font.family: Theme.sans
            font.pixelSize: 20
            font.weight: Font.DemiBold
            wrapMode: Text.WordWrap
        }
        Text {
            Layout.fillWidth: true
            text: texts.lockMessage
            color: Theme.textSecondary
            font.family: Theme.sans
            font.pixelSize: 13
            wrapMode: Text.WordWrap
        }

        LicenseLoginCode {
            Layout.fillWidth: true
            visible: gate.waitingCode
        }

        LicenseGateActions {
            Layout.fillWidth: true
            Layout.topMargin: 6
            visible: !gate.waitingCode
            wantsPayment: gate.wantsPayment
        }

        WarningNote {
            Layout.fillWidth: true
            visible: text.length > 0
            text: texts.problemText
        }

        LicenseGateFooter { Layout.fillWidth: true }
    }
}

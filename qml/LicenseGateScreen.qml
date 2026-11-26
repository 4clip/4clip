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
    // Janela estreita: só o conteúdo, sem o lado da marca.
    readonly property bool wide: width >= 820
    readonly property bool wantsPayment: license.lockReason === LicenseController.LockReason.Expired
                                         || license.lockReason === LicenseController.LockReason.TrialUsed

    visible: license.enabled && license.locked
    modal: true
    dim: true
    z: 1000
    padding: 8
    width: Math.min(940, (parent ? parent.width : 940) - 48)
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

    contentItem: RowLayout {
        spacing: 0

        LicenseBrandPanel {
            visible: gate.wide
            Layout.preferredWidth: 420
            Layout.fillHeight: true
        }

        ColumnLayout {
            Layout.fillWidth: true
            Layout.margins: 28
            Layout.alignment: Qt.AlignVCenter
            spacing: 14

            RowLayout {
                visible: !gate.wide
                spacing: 8
                BrandMark { markHeight: 16 }
                Text {
                    text: "4clip"
                    color: Theme.text
                    font.family: Theme.sans
                    font.pixelSize: 15
                    font.weight: Font.Bold
                }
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
}

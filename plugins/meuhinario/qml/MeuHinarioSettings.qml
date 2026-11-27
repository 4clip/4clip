pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Layouts
import FourclipUi

// Configurações › Plugins › Meu Hinário: conta, sincronização, hinários sem internet e as
// configurações de apresentação da conta (editadas no Meu Hinário).
ColumnLayout {
    id: root

    required property var controller
    readonly property var account: controller.account

    spacing: 16

    LoginCard {
        Layout.fillWidth: true
        visible: !root.account.signedIn
        account: root.account
    }

    SettingsCard {
        Layout.fillWidth: true
        visible: root.account.signedIn
        title: qsTr("Conta")

        RowLayout {
            Layout.fillWidth: true
            spacing: 8

            ColumnLayout {
                Layout.fillWidth: true
                spacing: 2
                Text {
                    text: root.account.userName
                    color: Theme.text
                    font.family: Theme.sans
                    font.pixelSize: 14
                    font.weight: Font.DemiBold
                }
                Text {
                    text: root.account.userEmail
                    color: Theme.textSecondary
                    font.family: Theme.mono
                    font.pixelSize: 12
                }
            }
            TButton {
                implicitHeight: 36
                text: qsTr("Gerenciar conta")
                onClicked: root.account.openAccountPage()
            }
            TButton {
                implicitHeight: 36
                text: qsTr("Sair")
                onClicked: root.account.logout()
            }
        }
    }

    // Saiu sem resposta do servidor (o acesso pode continuar valendo na conta) ou a sessão expirou
    // (os hinos guardados ficam). Texto traduzido no AccountService; some no próximo login.
    Text {
        Layout.fillWidth: true
        visible: text.length > 0
        text: root.account.notice
        color: Theme.warningText
        font.family: Theme.sans
        font.pixelSize: 12
        wrapMode: Text.WordWrap
    }

    SettingsCard {
        Layout.fillWidth: true
        visible: root.account.signedIn
        title: qsTr("Sincronização")
        description: qsTr("Hinos, hinários e configurações de apresentação. Sem internet, o 4clip usa o que está guardado aqui.")

        RowLayout {
            Layout.fillWidth: true
            Text {
                Layout.fillWidth: true
                text: root.account.syncText
                color: root.account.online ? Theme.success : Theme.warning
                font.family: Theme.sans
                font.pixelSize: 12
                wrapMode: Text.WordWrap
            }
            TButton {
                implicitHeight: 36
                enabled: !root.account.syncing
                text: qsTr("Sincronizar agora")
                onClicked: root.account.sync()
            }
        }
    }

    SettingsCard {
        Layout.fillWidth: true
        visible: root.account.signedIn
        title: qsTr("Hinários sem internet")
        description: qsTr("Os hinos da fila e os já abertos ficam sempre guardados. Marque hinários inteiros para buscar qualquer hino sem internet. Usando %1.").arg(root.account.diskUsage)

        Repeater {
            model: root.account.hymnals

            TSwitchRow {
                required property var modelData
                Layout.fillWidth: true
                title: modelData.personal ? qsTr("%1 (pessoal) · %n hino(s)", "", modelData.count).arg(modelData.name)
                                          : qsTr("%1 · %n hino(s)", "", modelData.count).arg(modelData.name)
                info: modelData.description ?? ""
                checked: modelData.offline
                onToggled: root.account.toggleOffline(modelData.id)
            }
        }
    }

    SettingsCard {
        Layout.fillWidth: true
        visible: root.account.signedIn
        title: qsTr("Configurações de apresentação")
        description: qsTr("Editadas em meuhinario.com.br. Cada input Hinário escolhe uma delas.")

        Repeater {
            model: root.account.settings

            Text {
                required property var modelData
                Layout.fillWidth: true
                text: qsTr("%1 · %2 · %n linha(s) por tela", "", modelData.linesPerSlide)
                          .arg(modelData.isDefault ? qsTr("%1 (padrão)").arg(modelData.name) : modelData.name)
                          .arg(modelData.lowerThird ? qsTr("sobre a câmera") : qsTr("tela cheia"))
                color: Theme.text
                font.family: Theme.sans
                font.pixelSize: 13
            }
        }
    }
}

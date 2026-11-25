pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Layouts

// Um plugin instalado de pacote (processo separado): estado do processo, assinatura,
// permissões, página de configuração do pacote, registro, ativar/desativar, voltar versão e
// desinstalar.
SettingsCard {
    id: card

    required property string pluginId
    required property string name
    required property string version
    required property string vendor
    required property string pluginDescription
    required property var permissions
    required property bool signed
    required property string problem
    required property bool active
    required property string processState
    required property string failureReason
    required property string previousVersion
    required property string pendingVersion
    readonly property bool hasProblem: problem.length > 0

    title: name

    RowLayout {
        Layout.fillWidth: true
        spacing: 12

        ColumnLayout {
            Layout.fillWidth: true
            spacing: 4

            Text {
                Layout.fillWidth: true
                text: card.pluginDescription
                color: Theme.text
                font.family: Theme.sans
                font.pixelSize: 13
                wrapMode: Text.WordWrap
            }
            Text {
                Layout.fillWidth: true
                text: qsTr("%1 · versão %2 · %3").arg(card.pluginId).arg(card.version).arg(card.vendor)
                color: Theme.textTertiary
                font.family: Theme.mono
                font.pixelSize: 12
                elide: Text.ElideRight
            }
        }
        PluginStatePill {
            processState: card.active ? card.processState : "stopped"
        }
        TSwitch {
            checked: card.active
            enabled: !card.hasProblem
            Accessible.name: qsTr("Ativar o plugin %1").arg(card.name)
            onToggled: checked ? App.plugins.activate(card.pluginId)
                               : App.plugins.deactivate(card.pluginId)
        }
    }

    Text {
        Layout.fillWidth: true
        text: card.signed ? qsTr("Assinado pela loja. O 4clip conferiu antes de instalar.")
                                    : qsTr("Sem assinatura da loja (desenvolvedor). Só roda com a opção de desenvolvedor ligada.")
        color: card.signed ? Theme.textSecondary : Theme.warningText
        font.family: Theme.sans
        font.pixelSize: 12
        wrapMode: Text.WordWrap
    }

    Text {
        Layout.fillWidth: true
        visible: card.hasProblem || card.failureReason.length > 0
        text: card.hasProblem ? card.problem : card.failureReason
        color: Theme.dangerText
        font.family: Theme.sans
        font.pixelSize: 12
        wrapMode: Text.WordWrap
    }

    Text {
        Layout.fillWidth: true
        visible: card.pendingVersion.length > 0
        text: qsTr("Atualização pronta: a versão %1 entra quando o plugin sair do ar.").arg(card.pendingVersion)
        color: Theme.warningText
        font.family: Theme.sans
        font.pixelSize: 12
        wrapMode: Text.WordWrap
    }

    PluginPermissionList {
        Layout.fillWidth: true
        permissions: card.permissions
    }

    PluginSettingsLoader {
        pluginId: card.pluginId
    }

    PluginLogView {
        id: logView
        Layout.fillWidth: true
        pluginId: card.pluginId
    }

    RowLayout {
        Layout.fillWidth: true
        spacing: 8

        TButton {
            text: logView.expanded ? qsTr("Esconder registro") : qsTr("Ver registro")
            onClicked: logView.expanded = !logView.expanded
        }
        TButton {
            visible: card.previousVersion.length > 0
            text: qsTr("Voltar à versão %1").arg(card.previousVersion)
            onClicked: App.externalPlugins.rollBack(card.pluginId)
        }
        Item {
            Layout.fillWidth: true
        }
        TButton {
            text: qsTr("Desinstalar")
            ink: Theme.dangerText
            onClicked: confirmUninstall.open()
        }
    }

    ConfirmDialog {
        id: confirmUninstall
        title: qsTr("Desinstalar %1?").arg(card.name)
        message: qsTr("Os inputs deste plugin continuam no preset e aparecem como plugin não instalado. Os dados do plugin ficam guardados.")
        confirmText: qsTr("Desinstalar")
        onConfirmed: App.externalPlugins.uninstall(card.pluginId)
    }
}

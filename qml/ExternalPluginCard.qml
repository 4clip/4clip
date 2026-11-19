pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Layouts

// Um plugin instalado de pacote (processo separado): estado do processo, assinatura,
// permissões, registro, ativar/desativar, voltar versão e desinstalar.
SettingsCard {
    id: card

    required property var modelData
    readonly property bool hasProblem: card.modelData.problem.length > 0

    title: card.modelData.name

    RowLayout {
        Layout.fillWidth: true
        spacing: 12

        ColumnLayout {
            Layout.fillWidth: true
            spacing: 4

            Text {
                Layout.fillWidth: true
                text: card.modelData.description
                color: Theme.text
                font.family: Theme.sans
                font.pixelSize: 13
                wrapMode: Text.WordWrap
            }
            Text {
                Layout.fillWidth: true
                text: qsTr("%1 · versão %2 · %3").arg(card.modelData.id).arg(card.modelData.version).arg(card.modelData.vendor)
                color: Theme.textTertiary
                font.family: Theme.mono
                font.pixelSize: 12
                elide: Text.ElideRight
            }
        }
        PluginStatePill {
            processState: card.modelData.active ? card.modelData.state : "stopped"
        }
        TSwitch {
            checked: card.modelData.active
            enabled: !card.hasProblem
            Accessible.name: qsTr("Ativar o plugin %1").arg(card.modelData.name)
            onToggled: checked ? App.plugins.activate(card.modelData.id)
                               : App.plugins.deactivate(card.modelData.id)
        }
    }

    Text {
        Layout.fillWidth: true
        text: card.modelData.signed ? qsTr("Assinado pela loja. O Take conferiu antes de instalar.")
                                    : qsTr("Sem assinatura da loja (desenvolvedor). Só roda com a opção de desenvolvedor ligada.")
        color: card.modelData.signed ? Theme.textSecondary : Theme.warningText
        font.family: Theme.sans
        font.pixelSize: 12
        wrapMode: Text.WordWrap
    }

    Text {
        Layout.fillWidth: true
        visible: card.hasProblem || card.modelData.failureReason.length > 0
        text: card.hasProblem ? card.modelData.problem : card.modelData.failureReason
        color: Theme.dangerText
        font.family: Theme.sans
        font.pixelSize: 12
        wrapMode: Text.WordWrap
    }

    Text {
        Layout.fillWidth: true
        visible: card.modelData.pendingVersion.length > 0
        text: qsTr("Atualização pronta: a versão %1 entra quando o plugin sair do ar.").arg(card.modelData.pendingVersion)
        color: Theme.warningText
        font.family: Theme.sans
        font.pixelSize: 12
        wrapMode: Text.WordWrap
    }

    PluginPermissionList {
        Layout.fillWidth: true
        permissions: card.modelData.permissions
    }

    PluginLogView {
        id: logView
        Layout.fillWidth: true
        pluginId: card.modelData.id
    }

    RowLayout {
        Layout.fillWidth: true
        spacing: 8

        TButton {
            text: logView.expanded ? qsTr("Esconder registro") : qsTr("Ver registro")
            onClicked: logView.expanded = !logView.expanded
        }
        TButton {
            visible: card.modelData.previousVersion.length > 0
            text: qsTr("Voltar à versão %1").arg(card.modelData.previousVersion)
            onClicked: App.externalPlugins.rollBack(card.modelData.id)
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
        title: qsTr("Desinstalar %1?").arg(card.modelData.name)
        message: qsTr("Os inputs deste plugin continuam no preset e aparecem como plugin não instalado. Os dados do plugin ficam guardados.")
        confirmText: qsTr("Desinstalar")
        onConfirmed: App.externalPlugins.uninstall(card.modelData.id)
    }
}

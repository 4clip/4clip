import QtQuick
import QtQuick.Layouts

// Opção de desenvolvedor: permitir pacotes sem a assinatura da loja.
SettingsCard {
    title: qsTr("Desenvolvedor")
    description: qsTr("Para quem está escrevendo um plugin. Deixe desligado no computador do evento.")

    RowLayout {
        Layout.fillWidth: true
        spacing: 12

        ColumnLayout {
            Layout.fillWidth: true
            spacing: 4

            Text {
                text: qsTr("Permitir plugins sem assinatura")
                color: Theme.text
                font.family: Theme.sans
                font.pixelSize: 13
            }
            Text {
                Layout.fillWidth: true
                text: qsTr("Um pacote sem assinatura não passou pela revisão da loja e pode fazer qualquer coisa que um programa faz neste computador.")
                color: App.externalPlugins.allowUnsigned ? Theme.warningText : Theme.textSecondary
                font.family: Theme.sans
                font.pixelSize: 12
                wrapMode: Text.WordWrap
            }
        }
        TSwitch {
            checked: App.externalPlugins.allowUnsigned
            Accessible.name: qsTr("Permitir plugins sem assinatura")
            onToggled: App.externalPlugins.allowUnsigned = checked
        }
    }
}

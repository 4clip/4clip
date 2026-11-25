pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Layouts

// Um plugin que vem com o 4clip: ativar/desativar e, se ativo, a página de configuração dele.
ColumnLayout {
    id: entry

    required property var modelData

    spacing: 16

    SettingsCard {
        Layout.fillWidth: true
        title: entry.modelData.name

        RowLayout {
            Layout.fillWidth: true
            spacing: 12

            ColumnLayout {
                Layout.fillWidth: true
                spacing: 4

                Text {
                    Layout.fillWidth: true
                    text: entry.modelData.description
                    color: Theme.text
                    font.family: Theme.sans
                    font.pixelSize: 13
                    wrapMode: Text.WordWrap
                }
                Text {
                    text: qsTr("%1 · versão %2 · vem com o 4clip").arg(entry.modelData.id).arg(entry.modelData.version)
                    color: Theme.textTertiary
                    font.family: Theme.mono
                    font.pixelSize: 12
                }
                Text {
                    visible: entry.modelData.problem.length > 0
                    text: entry.modelData.problem
                    color: Theme.dangerText
                    font.family: Theme.sans
                    font.pixelSize: 12
                }
            }
            Text {
                text: entry.modelData.active ? qsTr("Ativado") : qsTr("Ativar")
                color: Theme.textSecondary
                font.family: Theme.sans
                font.pixelSize: 12
            }
            TSwitch {
                checked: entry.modelData.active
                enabled: entry.modelData.problem.length === 0
                Accessible.name: qsTr("Ativar o plugin %1").arg(entry.modelData.name)
                onToggled: checked ? App.plugins.activate(entry.modelData.id)
                                   : App.plugins.deactivate(entry.modelData.id)
            }
        }
    }

    Loader {
        Layout.fillWidth: true
        active: entry.modelData.active && entry.modelData.settingsPage.toString().length > 0
        visible: active
        Component.onCompleted: reload()
        onActiveChanged: reload()

        function reload() {
            if (active)
                setSource(entry.modelData.settingsPage, { controller: App.plugins.controller(entry.modelData.id) })
        }
    }
}

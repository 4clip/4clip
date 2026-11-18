pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Layouts

// Configurações › Plugins: o que vem de outros apps (ex.: Meu Hinário). Ativar aqui é
// "instalar" na versão 1; a página de configuração do plugin aparece logo abaixo dele.
ColumnLayout {
    id: page

    spacing: 16

    SettingsPageHeader {
        Layout.fillWidth: true
        title: qsTr("Plugins")
        description: qsTr("Recursos que não fazem parte do switcher e vêm de outros apps. Um plugin nunca decide o que vai ao ar.")
    }

    Repeater {
        model: App.plugins.plugins

        ColumnLayout {
            id: entry
            required property var modelData
            Layout.fillWidth: true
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
                            text: qsTr("%1 · versão %2 · vem com o Take").arg(entry.modelData.id).arg(entry.modelData.version)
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
    }

    Text {
        Layout.fillWidth: true
        visible: App.plugins.plugins.length === 0
        text: qsTr("Nenhum plugin disponível nesta versão.")
        color: Theme.textSecondary
        font.family: Theme.sans
        font.pixelSize: 13
    }

    Rectangle {
        Layout.fillWidth: true
        implicitHeight: note.implicitHeight + 20
        radius: Theme.radiusCard
        color: Theme.frame
        border.color: Theme.cardBorder

        Text {
            id: note
            x: 12
            y: 10
            width: parent.width - 24
            text: qsTr("Nesta versão os plugins vêm junto com o Take: instalar é ativar aqui. Plugins de outros desenvolvedores chegarão depois, rodando em processo separado.")
            color: Theme.textSecondary
            font.family: Theme.sans
            font.pixelSize: 12
            wrapMode: Text.WordWrap
        }
    }
}

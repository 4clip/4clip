pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Layouts
import FourclipUi

// Configurações › Plugins › Bíblia: as versões do Meu Hinário (baixar, atualizar, remover), o
// espaço usado neste computador e a lista de versões (atualizada ou a última, sem internet).
ColumnLayout {
    id: root

    required property var controller
    readonly property var versions: controller.versions

    spacing: 16

    SettingsCard {
        Layout.fillWidth: true
        title: qsTr("Versões da Bíblia")
        description: qsTr("Baixe a versão uma vez e use sem internet no evento. O texto vem do Meu Hinário, sem conta.")

        VersionDownloadsCard {
            Layout.fillWidth: true
            versions: root.versions
        }

        RowLayout {
            Layout.fillWidth: true
            spacing: 8

            ColumnLayout {
                Layout.fillWidth: true
                spacing: 2
                Text {
                    Layout.fillWidth: true
                    text: qsTr("Espaço usado: %1").arg(root.versions.diskUsage)
                    color: Theme.text
                    font.family: Theme.sans
                    font.pixelSize: 12
                }
                Text {
                    Layout.fillWidth: true
                    text: root.versions.catalogOffline ? qsTr("Lista de versões: sem internet (mostrando a última lista)")
                                                       : qsTr("Lista de versões: atualizada")
                    color: root.versions.catalogOffline ? Theme.warningText : Theme.textSecondary
                    font.family: Theme.sans
                    font.pixelSize: 12
                    wrapMode: Text.WordWrap
                }
            }
            TButton {
                implicitHeight: 36
                text: qsTr("Atualizar lista")
                onClicked: root.versions.refresh()
            }
        }
    }
}

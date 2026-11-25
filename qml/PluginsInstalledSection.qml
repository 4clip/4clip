pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Dialogs
import QtQuick.Layouts

// Configurações › Plugins › Instalados: os que vêm com o 4clip, os instalados de pacote
// (processo separado), "Instalar de arquivo…" e a opção de desenvolvedor.
ColumnLayout {
    id: section

    spacing: 16

    function showInstall(file: url) { installDialog.show(file) }

    RowLayout {
        Layout.fillWidth: true
        spacing: 12

        Text {
            Layout.fillWidth: true
            text: qsTr("Pacotes .4clipplugin vêm da loja ou de um arquivo. O 4clip confere a assinatura antes de instalar.")
            color: Theme.textSecondary
            font.family: Theme.sans
            font.pixelSize: 12
            wrapMode: Text.WordWrap
        }
        TButton {
            text: qsTr("Instalar de arquivo…")
            onClicked: picker.open()
        }
    }

    FileDialog {
        id: picker
        title: qsTr("Escolher pacote de plugin")
        nameFilters: [qsTr("Pacotes de plugin (*.4clipplugin)")]
        onAccepted: installDialog.show(selectedFile)
    }

    PluginInstallDialog {
        id: installDialog
    }

    Repeater {
        model: App.externalPlugins.model

        ExternalPluginCard {
            Layout.fillWidth: true
        }
    }

    Repeater {
        model: App.plugins.plugins.filter(plugin => !plugin.external)

        PluginBuiltinCard {
            Layout.fillWidth: true
        }
    }

    Text {
        Layout.fillWidth: true
        visible: App.plugins.plugins.length === 0
        text: qsTr("Nenhum plugin instalado. Procure na loja ou instale de um arquivo.")
        color: Theme.textSecondary
        font.family: Theme.sans
        font.pixelSize: 13
    }

    PluginDeveloperCard {
        Layout.fillWidth: true
    }
}

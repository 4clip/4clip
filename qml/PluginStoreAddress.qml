import QtQuick
import QtQuick.Layouts

// Endereço da loja de plugins (vazio = não configurada) e o botão de buscar de novo.
RowLayout {
    id: row

    spacing: 8

    Text {
        text: qsTr("Endereço da loja")
        color: Theme.textSecondary
        font.family: Theme.sans
        font.pixelSize: 12
    }
    TTextField {
        id: field
        Layout.fillWidth: true
        mono: true
        text: App.pluginStore.url
        placeholderText: qsTr("https://… (pergunte a quem cuida do 4clip na sua igreja)")
        Accessible.name: qsTr("Endereço da loja")
        onEditingFinished: {
            if (text !== App.pluginStore.url) {
                App.pluginStore.url = text
                App.pluginStore.refresh()
            }
        }
    }
    TButton {
        text: qsTr("Buscar de novo")
        enabled: App.pluginStore.status !== "loading" && App.pluginStore.status !== "notConfigured"
        onClicked: App.pluginStore.refresh()
    }
}

pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Layouts

// Página de um plugin da loja: o que faz, como usar, permissões, compatibilidade, versões,
// desenvolvedor e Instalar/Atualizar. Os dados vêm de App.pluginStore.details.
ColumnLayout {
    id: page

    property string pluginId
    property var entry: ({})
    readonly property var details: App.pluginStore.details.id === pluginId ? App.pluginStore.details : ({})
    readonly property var download: App.pluginStore.downloads[pluginId]
    readonly property string pluginState: entry.state ?? "available"
    signal back

    spacing: 14

    RowLayout {
        Layout.fillWidth: true
        spacing: 8

        TButton {
            text: qsTr("‹ Loja")
            onClicked: page.back()
        }
        Item {
            Layout.fillWidth: true
        }
        PluginStoreBadge {
            pluginState: page.pluginState
        }
        TButton {
            visible: page.pluginState === "available" || page.pluginState === "update"
            enabled: page.download === undefined
            text: page.download !== undefined ? qsTr("Baixando… %1%").arg(page.percent())
                 : page.pluginState === "update" ? qsTr("Atualizar para %1").arg(page.entry.version)
                 : qsTr("Instalar")
            fill: Theme.primary
            ink: Theme.textOnPrimary
            onClicked: App.pluginStore.install(page.pluginId)
        }
        TButton {
            visible: page.download !== undefined
            text: qsTr("Cancelar")
            onClicked: App.pluginStore.cancel(page.pluginId)
        }
    }

    Text {
        Layout.fillWidth: true
        text: page.details.name ?? page.entry.name ?? ""
        color: Theme.text
        font.family: Theme.sans
        font.pixelSize: 24
        font.weight: Font.Bold
    }
    Text {
        Layout.fillWidth: true
        text: qsTr("%1 · versão %2 · %3").arg(page.pluginId).arg(page.entry.version ?? "").arg(page.formatSize(page.entry.size ?? 0))
        color: Theme.textTertiary
        font.family: Theme.mono
        font.pixelSize: 12
    }
    Text {
        Layout.fillWidth: true
        visible: page.details.loading === true || (page.details.error ?? "").length > 0
        text: page.details.loading === true ? qsTr("Buscando os detalhes…") : (page.details.error ?? "")
        color: page.details.loading === true ? Theme.textSecondary : Theme.dangerText
        font.family: Theme.sans
        font.pixelSize: 12
        wrapMode: Text.WordWrap
    }
    Text {
        Layout.fillWidth: true
        text: page.details.description ?? page.entry.summary ?? ""
        color: Theme.textSecondary
        font.family: Theme.sans
        font.pixelSize: 13
        wrapMode: Text.WordWrap
    }

    PluginStoreHowTo {
        Layout.fillWidth: true
        steps: page.details.howTo ?? []
    }

    PluginPermissionList {
        Layout.fillWidth: true
        visible: page.details.permissions !== undefined
        permissions: page.details.permissions ?? []
    }

    Text {
        Layout.fillWidth: true
        visible: page.pluginState === "pending"
        text: qsTr("Atualização pronta: a versão %1 entra quando o plugin sair do ar.").arg(page.entry.pendingVersion ?? "")
        color: Theme.warningText
        font.family: Theme.sans
        font.pixelSize: 12
        wrapMode: Text.WordWrap
    }

    PluginStoreScreenshots {
        Layout.fillWidth: true
        shots: page.details.loading === true ? [] : (page.details.screenshots ?? [])
    }

    PluginStoreFacts {
        Layout.fillWidth: true
        // Só com os detalhes já chegados: durante a busca os fatos seriam inventados.
        visible: page.details.id !== undefined && page.details.loading !== true && page.details.error === undefined
        details: page.details
    }

    function percent(): int {
        if (!download || download.total <= 0)
            return 0
        return Math.round(download.received * 100 / download.total)
    }

    function formatSize(bytes: real): string {
        return qsTr("%1 MB").arg(Number(bytes / 1048576).toLocaleString(Qt.locale(), "f", 1))
    }
}

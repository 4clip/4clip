pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

// Configurações (casca B do design/STYLE.md): seções à esquerda, página à direita.
// As alterações valem na hora e vão para o preset quando ele for salvo.
Popup {
    id: dialog

    property string page: "geral"
    signal presetsRequested

    modal: true
    dim: true
    padding: 0
    anchors.centerIn: Overlay.overlay
    width: Math.min(1120, (parent ? parent.width : 1120) - 48)
    height: Math.min(780, (parent ? parent.height : 780) - 48)
    closePolicy: Popup.CloseOnEscape

    function openAt(key) {
        if (key !== undefined && key.length > 0)
            page = key
        open()
    }

    // Abas de inputs já com uma aba escolhida para editar ("" = Todos).
    function openTabs(groupKey) {
        page = "abas"
        open()
        const tabs = body.item as TabsPage
        if (tabs)
            tabs.selected = groupKey
    }

    // Transições com o botão `index` (0–3) em edição (--open=transicoes:<n>, capturas).
    function openTransitions(index) {
        page = "transicoes"
        open()
        const transitions = body.item as TransitionsPage
        if (transitions)
            transitions.selected = index
    }

    // Plugins na aba Loja, ou na página do plugin `pluginId` (--open=plugin-store[:<id>], capturas).
    function openPluginStore(pluginId) {
        page = "plugins"
        open()
        const plugins = body.item as PluginsPage
        if (plugins)
            plugins.showStore(pluginId)
    }

    // Plugins com o diálogo de instalar o pacote `file` (--open=plugin-install:<arquivo>, capturas).
    function openPluginInstall(file) {
        page = "plugins"
        open()
        const plugins = body.item as PluginsPage
        if (plugins)
            plugins.showInstall(file)
    }

    // Webhooks já com o diálogo Novo webhook aberto (--open=webhook-new).
    function openWebhookNew() {
        page = "webhooks"
        open()
        const webhooks = body.item as WebhooksPage
        if (webhooks)
            webhooks.openNew()
    }

    // Webhooks com o diálogo Editar do webhook `id` aberto (--open=webhook-edit:<id>).
    function openWebhookEdit(id) {
        page = "webhooks"
        open()
        const webhooks = body.item as WebhooksPage
        if (webhooks)
            webhooks.openEdit(id)
    }

    // Gravação de atalho em andamento não sobrevive ao diálogo fechado.
    onClosed: App.shortcuts.cancelRecording()

    ModalTracker { watched: dialog }
    Overlay.modal: Rectangle { color: Theme.scrim }

    background: Rectangle {
        radius: Theme.radiusWindow
        color: Theme.panel
        border.color: Theme.panelBorder
    }

    contentItem: ColumnLayout {
        spacing: 0

        DialogHeader {
            Layout.fillWidth: true
            title: qsTr("Configurações")
            subtitle: qsTr("%1 · %2").arg(App.projectName).arg(App.formatLabel)
            onCloseRequested: dialog.close()
        }

        Rectangle { Layout.fillWidth: true; Layout.preferredHeight: 1; color: Theme.panelBorder }

        RowLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            spacing: 0

            SettingsNav {
                Layout.preferredWidth: 240
                Layout.fillHeight: true
                current: dialog.page
                onChosen: key => {
                    if (key === "presets") {
                        dialog.close()
                        dialog.presetsRequested()
                    } else {
                        dialog.page = key
                    }
                }
            }

            Rectangle { Layout.preferredWidth: 1; Layout.fillHeight: true; color: Theme.panelBorder }

            Flickable {
                Layout.fillWidth: true
                Layout.fillHeight: true
                contentHeight: body.height + 48
                clip: true
                boundsBehavior: Flickable.StopAtBounds
                ScrollBar.vertical: ScrollBar {}

                Loader {
                    id: body
                    x: 28
                    y: 24
                    // A tabela de saídas, as duas colunas da API e os quatro formatos de vídeo pedem
                    // mais largura que os formulários.
                    width: Math.min(parent.width - 56, dialog.page === "saidas" || dialog.page === "api"
                                                         || dialog.page === "webhooks" || dialog.page === "video"
                                                         ? 1000 : 760)
                    sourceComponent: dialog.page === "transmissao" ? streamingPage
                                   : dialog.page === "saidas" ? outputsPage
                                   : dialog.page === "gravacao" ? recordingPage
                                   : dialog.page === "abas" ? tabsPage
                                   : dialog.page === "atalhos" ? shortcutsPage
                                   : dialog.page === "audio" ? audioPage
                                   : dialog.page === "video" ? videoPage
                                   : dialog.page === "transicoes" ? transitionsPage
                                   : dialog.page === "plugins" ? pluginsPage
                                   : dialog.page === "webhooks" ? webhooksPage
                                   : dialog.page === "sobre" ? aboutPage
                                   : dialog.page === "api" ? apiPage
                                   : dialog.page === "assistente" ? assistantPage
                                   : dialog.page === "assinatura" ? licensePage : generalPage
                }
            }
        }

        Rectangle { Layout.fillWidth: true; Layout.preferredHeight: 1; color: Theme.panelBorder }

        RowLayout {
            Layout.fillWidth: true
            Layout.preferredHeight: 60
            Layout.leftMargin: 20
            Layout.rightMargin: 16

            Text {
                Layout.fillWidth: true
                text: qsTr("Alterações aplicadas na hora. Salve o preset para guardar.")
                color: Theme.textSecondary
                font.family: Theme.sans
                font.pixelSize: 12
            }
            TButton {
                text: qsTr("Fechar")
                onClicked: dialog.close()
            }
        }
    }

    Component { id: generalPage; SettingsGeneralPage {} }
    Component { id: streamingPage; StreamingPage {} }
    Component { id: recordingPage; RecordingPage { onPageRequested: key => dialog.page = key } }
    Component { id: tabsPage; TabsPage { selected: App.currentUserGroup } }
    Component { id: shortcutsPage; ShortcutsPage {} }
    Component { id: audioPage; AudioSettingsPage {} }
    Component { id: videoPage; VideoSettingsPage {} }
    Component { id: outputsPage; OutputsPage {} }
    Component { id: pluginsPage; PluginsPage {} }
    Component { id: apiPage; ApiSettingsPage {} }
    Component { id: assistantPage; AssistantSettingsPage {} }
    Component { id: licensePage; LicenseSettingsPage {} }
    Component { id: webhooksPage; WebhooksPage {} }
    Component { id: transitionsPage; TransitionsPage {} }
    Component { id: aboutPage; SettingsAboutPage {} }
}

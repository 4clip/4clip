pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import FourclipUi

// Janela Hinário: mesa de trabalho fora do ar (não modal). Hinários e favoritos, busca, as
// estrofes do hino escolhido, "Apresentar agora" (troca o hino dos inputs Hinário, sem cortar)
// e a fila do evento; no pé, o hino no ar andando tela por tela (HymnalLiveBar). Abre pelo
// botão da aba, pela lupa do cartão ou pelo atalho.
Window {
    id: window

    required property var controller
    property var hostWindow
    readonly property var hub: controller.hub
    readonly property var browser: controller.browser
    readonly property var account: controller.account
    readonly property var opened: browser.opened
    readonly property var placement: controller.placement

    transientParent: hostWindow
    title: qsTr("Hinário · Meu Hinário")
    width: 1120
    height: 780
    minimumWidth: 860
    minimumHeight: 600
    color: Theme.panel
    visible: hub.windowOpen
    onClosing: {
        window.savePlacement()
        window.hub.windowOpen = false
    }
    // Lembra onde a janela estava (WindowPlacement): volta ao abrir, guarda ao fechar.
    onVisibleChanged: visible ? window.restorePlacement() : window.savePlacement()
    Component.onCompleted: if (visible) window.restorePlacement()

    // WindowPlacement: o lugar salvo, se cai na tela da janela principal; senão, centrada nela.
    function restorePlacement() {
        const rect = window.placement.restoreNear(window.hostWindow, Qt.size(window.width, window.height))
        window.width = rect.width
        window.height = rect.height
        window.x = rect.x
        window.y = rect.y
    }
    function savePlacement() {
        window.placement.save(Qt.rect(window.x, window.y, window.width, window.height))
    }

    Shortcut {
        sequence: "Esc"
        onActivated: window.hub.windowOpen = false
    }

    component SectionLabel: Text {
        color: Theme.textSecondary
        font.family: Theme.sans
        font.pixelSize: 11
        font.weight: Font.Bold
        font.letterSpacing: 1.2
    }

    ColumnLayout {
        anchors.fill: parent
        spacing: 0

        RowLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            spacing: 0

            HymnalSidebar {
                Layout.fillWidth: false
                Layout.preferredWidth: 220
                Layout.fillHeight: true
                account: window.account
                browser: window.browser
            }

            // Busca e resultados
            ColumnLayout {
                Layout.fillWidth: true
                Layout.fillHeight: true
                Layout.margins: 14
                spacing: 10

                TTextField {
                    Layout.fillWidth: true
                    placeholderText: qsTr("Número ou título")
                    text: window.browser.query
                    onTextEdited: window.browser.query = text
                    Component.onCompleted: forceActiveFocus()
                }
                SectionLabel {
                    text: window.browser.searchingOnline ? qsTr("RESULTADOS · %1 · buscando no Meu Hinário…").arg(window.browser.results.length)
                                                         : qsTr("RESULTADOS · %1").arg(window.browser.results.length)
                }
                ListView {
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    clip: true
                    spacing: 2
                    model: window.browser.results
                    ScrollBar.vertical: ScrollBar {}

                    delegate: TButton {
                        required property var modelData
                        width: ListView.view.width
                        implicitHeight: 44
                        alignLeft: true
                        text: qsTr("%1 · %2").arg(modelData.number).arg(modelData.name)
                        subtitle: modelData.hymnalDescription ? qsTr("%1 · %2").arg(modelData.hymnalName).arg(modelData.hymnalDescription)
                                                          : modelData.hymnalName
                        fill: window.opened.id === modelData.id ? Theme.selected : "transparent"
                        stroke: window.opened.id === modelData.id ? Theme.accent : "transparent"
                        onClicked: window.browser.open(modelData.id)
                    }
                }
                Text {
                    Layout.fillWidth: true
                    visible: window.browser.results.length === 0
                    text: window.account.online ? qsTr("Nenhum hino encontrado. Confira o número ou troque o hinário.")
                                                : qsTr("Sem internet, só aparecem os hinos guardados neste computador.")
                    color: Theme.textSecondary
                    font.family: Theme.sans
                    font.pixelSize: 12
                    wrapMode: Text.WordWrap
                }
            }

            Rectangle { Layout.preferredWidth: 1; Layout.fillHeight: true; color: Theme.panelBorder }

            // Hino escolhido
            ColumnLayout {
                // Largura fixa: sem fillWidth: false, o fillWidth dos filhos sobe e esta coluna toma
                // o lugar da busca.
                Layout.fillWidth: false
                Layout.preferredWidth: 320
                Layout.maximumWidth: 320
                Layout.fillHeight: true
                Layout.margins: 14
                spacing: 10

                SectionLabel { text: window.opened.id ? qsTr("HINO %1").arg(window.opened.number) : qsTr("ESCOLHA UM HINO") }
                Text {
                    Layout.fillWidth: true
                    text: window.opened.name || ""
                    color: Theme.text
                    font.family: Theme.sans
                    font.pixelSize: 15
                    font.weight: Font.DemiBold
                    wrapMode: Text.WordWrap
                }
                RowLayout {
                    visible: !!window.opened.id
                    spacing: 8
                    TButton {
                        implicitHeight: 36
                        text: qsTr("▶︎ Apresentar agora")
                        fill: Theme.primary
                        stroke: Theme.primary
                        ink: Theme.textOnPrimary
                        onClicked: window.hub.presentHymn(window.opened.id)
                    }
                    TButton {
                        implicitHeight: 36
                        text: qsTr("+ Pôr na fila")
                        onClicked: window.hub.enqueue(window.opened.id)
                    }
                }
                Text {
                    Layout.fillWidth: true
                    visible: !!window.opened.id
                    text: qsTr("“Apresentar agora” troca o hino dos inputs Hinário na primeira tela. Não corta: quem põe no ar é o switcher.")
                    color: Theme.textTertiary
                    font.family: Theme.sans
                    font.pixelSize: 11
                    wrapMode: Text.WordWrap
                }
                ListView {
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    clip: true
                    spacing: 6
                    model: window.opened.stanzas || []
                    ScrollBar.vertical: ScrollBar {}

                    delegate: Rectangle {
                        id: stanza
                        required property var modelData
                        width: ListView.view.width
                        implicitHeight: stanzaText.implicitHeight + 16
                        radius: Theme.radiusControl
                        color: Theme.card
                        border.color: Theme.cardBorder

                        Text {
                            id: stanzaText
                            x: 10
                            y: 8
                            width: parent.width - 20
                            text: stanza.modelData.tag.toUpperCase() + "\n" + stanza.modelData.preview
                            color: stanza.modelData.chorus ? Theme.warning : Theme.textSecondary
                            font.family: Theme.sans
                            font.pixelSize: 12
                            wrapMode: Text.WordWrap
                        }
                    }
                }
            }

            Rectangle { Layout.preferredWidth: 1; Layout.fillHeight: true; color: Theme.panelBorder }

            // Fila do evento
            HymnalQueue {
                Layout.fillWidth: false
                Layout.preferredWidth: 280
                Layout.maximumWidth: 280
                Layout.fillHeight: true
                Layout.margins: 14
                hub: window.hub
            }
        }

        // O hino no ar andando tela por tela, como um input Slides, sem sair da janela.
        HymnalLiveBar {
            Layout.fillWidth: true
            hub: window.hub
        }
    }
}

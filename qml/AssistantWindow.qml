pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import QtQuick.Window

import FourclipUi

// O chat do assistente (design/mockup/Assistant.dc.html, docs/ASSISTENTE.md › Interface).
// Janela própria, sem moldura e sempre acima da principal: os monitores de vídeo são janelas
// nativas e cobririam um painel desenhado dentro da janela principal. Abre no canto de baixo à
// direita, ao lado do trilho; o cabeçalho arrasta.
Window {
    id: chat

    required property Window hostWindow
    signal settingsRequested

    readonly property AssistantController assistant: App.assistant
    readonly property bool hasKey: App.assistantSettings.hasKey
    property bool moved: false

    flags: Qt.Tool | Qt.FramelessWindowHint
    transientParent: hostWindow
    width: 400
    height: Math.min(620, hostWindow.height - 120)
    color: Theme.panel
    title: qsTr("Assistente")

    // Canto de baixo à direita da janela principal, ao lado do trilho (52 px + margens).
    function place() {
        x = hostWindow.x + hostWindow.width - width - 68
        y = hostWindow.y + hostWindow.height - height - 24
    }

    onVisibleChanged: {
        if (!visible)
            return
        if (!moved)
            place()
        requestActivate()
        input.forceActiveFocus()
    }

    function submit() {
        if (chat.assistant.send(input.text))
            input.text = ""
    }

    Rectangle {
        anchors.fill: parent
        color: "transparent"
        border.color: Theme.fieldBorder
        z: 10
    }

    ColumnLayout {
        anchors.fill: parent
        spacing: 0

        // Cabeçalho: arrasta a janela.
        Rectangle {
            Layout.fillWidth: true
            implicitHeight: 48
            color: Theme.panel

            DragHandler {
                target: null
                onActiveChanged: {
                    if (active) {
                        chat.moved = true
                        chat.startSystemMove()
                    }
                }
            }

            RowLayout {
                anchors.fill: parent
                anchors.leftMargin: 14
                anchors.rightMargin: 10
                spacing: 8

                AssistantIcon { size: 18 }
                Text {
                    text: qsTr("Assistente")
                    color: Theme.text
                    font.family: Theme.sans
                    font.pixelSize: 14
                    font.weight: Font.DemiBold
                }
                Rectangle {
                    implicitWidth: betaText.implicitWidth + 10
                    implicitHeight: 18
                    radius: 5
                    color: Theme.selected
                    Text {
                        id: betaText
                        anchors.centerIn: parent
                        text: qsTr("BETA")
                        color: Theme.accentText
                        font.family: Theme.sans
                        font.pixelSize: 10
                        font.weight: Font.Bold
                    }
                }
                Item { Layout.fillWidth: true }
                TButton {
                    implicitHeight: 30
                    textSize: 12
                    text: qsTr("Limpar")
                    enabled: chat.assistant.messages.count > 0
                    onClicked: chat.assistant.clear()
                }
                TButton {
                    implicitWidth: 30
                    implicitHeight: 30
                    leftPadding: 0
                    rightPadding: 0
                    text: "✕"
                    Accessible.name: qsTr("Fechar o assistente")
                    onClicked: chat.close()
                }
            }
        }

        Rectangle { Layout.fillWidth: true; implicitHeight: 1; color: Theme.panelBorder }

        ListView {
            id: list
            Layout.fillWidth: true
            Layout.fillHeight: true
            clip: true
            spacing: 12
            topMargin: 14
            bottomMargin: 14
            leftMargin: 14
            rightMargin: 14
            boundsBehavior: Flickable.StopAtBounds
            model: chat.assistant.messages
            ScrollBar.vertical: ScrollBar {}
            onCountChanged: Qt.callLater(list.positionViewAtEnd)

            delegate: AssistantMessageView {
                width: list.width - list.leftMargin - list.rightMargin
            }

            header: Text {
                width: list.width - list.leftMargin - list.rightMargin
                bottomPadding: 12
                text: qsTr("Peça o que quer fazer no 4clip: preparar uma câmera, abrir um hino, começar a gravar. Eu preparo no preview e peço confirmação antes de qualquer coisa ir ao ar.")
                color: Theme.textSecondary
                font.family: Theme.sans
                font.pixelSize: 13
                lineHeight: 1.3
                wrapMode: Text.Wrap
            }

            footer: Text {
                visible: chat.assistant.busy
                height: visible ? implicitHeight + 12 : 0
                topPadding: 12
                text: qsTr("Pensando…")
                color: Theme.textSecondary
                font.family: Theme.sans
                font.pixelSize: 13
                font.italic: true
            }
        }

        // Sem chave: o chat explica onde colocar.
        Rectangle {
            visible: !chat.hasKey
            Layout.fillWidth: true
            Layout.margins: 12
            implicitHeight: keyRow.implicitHeight + 20
            radius: Theme.radiusControl
            color: Theme.warningBg
            border.color: Theme.warningBorder

            RowLayout {
                id: keyRow
                x: 10
                y: 10
                width: parent.width - 20
                spacing: 10
                Text {
                    Layout.fillWidth: true
                    text: qsTr("Para usar o assistente, coloque a chave de API da Anthropic nas configurações.")
                    color: Theme.warningText
                    font.family: Theme.sans
                    font.pixelSize: 12
                    wrapMode: Text.Wrap
                }
                TButton {
                    implicitHeight: 32
                    textSize: 12
                    text: qsTr("Configurar")
                    onClicked: chat.settingsRequested()
                }
            }
        }

        Rectangle { Layout.fillWidth: true; implicitHeight: 1; color: Theme.panelBorder }

        ColumnLayout {
            Layout.fillWidth: true
            Layout.margins: 12
            spacing: 8

            RowLayout {
                Layout.fillWidth: true
                spacing: 8

                TTextField {
                    id: input
                    Layout.fillWidth: true
                    implicitHeight: 40
                    enabled: chat.hasKey && !chat.assistant.busy && !chat.assistant.waitingOperator
                    placeholderText: chat.assistant.waitingOperator ? qsTr("Responda o cartão acima")
                                                                     : qsTr("Abre o hino 15 da Harpa Cristã")
                    Accessible.name: qsTr("Pedido ao assistente")
                    onAccepted: chat.submit()
                }
                // Etapa 6 (voz): segurar para falar ainda não existe.
                TButton {
                    implicitWidth: 40
                    implicitHeight: 40
                    leftPadding: 0
                    rightPadding: 0
                    enabled: false
                    Accessible.name: qsTr("Segure para falar")
                    contentItem: Item {
                        LineIcon {
                            anchors.centerIn: parent
                            size: 18
                            color: Theme.textButton
                            path: "M9 6a3 3 0 0 1 6 0v5a3 3 0 0 1-6 0z M5 11a7 7 0 0 0 14 0 M12 18v3"
                        }
                    }
                }
                TButton {
                    implicitHeight: 40
                    text: qsTr("Enviar")
                    fill: Theme.primary
                    stroke: Theme.primary
                    ink: Theme.textOnPrimary
                    enabled: input.enabled && input.text.trim().length > 0
                    onClicked: chat.submit()
                }
            }

            Text {
                Layout.fillWidth: true
                text: qsTr("Vão para a Anthropic o pedido e o estado do 4clip (nomes dos inputs, o que está no ar). Vídeo, áudio e chaves de transmissão não saem do computador.")
                color: Theme.textTertiary
                font.family: Theme.sans
                font.pixelSize: 11
                wrapMode: Text.Wrap
            }
        }
    }
}

pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Layouts

import FourclipUi

// Uma mensagem do chat do assistente (App.assistant.messages), desenhada pelo tipo:
//   user       o que o operador escreveu (balão à direita)
//   assistant  texto da IA
//   notice     aviso do 4clip (sem internet, a IA não respondeu)
//   action     ação feita (✓) ou que falhou (✕), com o motivo
//   confirm    cartão "Vai ao ar" / "Parar": Executar e Cancelar até o operador responder
//   choice     pergunta com botões; depois da escolha, fica travado com a opção marcada
// Quem decide o que roda é o App.assistant; aqui só se mostra e se repassa o clique.
Item {
    id: message

    required property int messageId
    required property string kind
    required property string text
    required property string detail
    required property string status
    required property bool danger
    required property var options
    required property string chosen

    implicitHeight: body.implicitHeight

    Loader {
        id: body
        width: parent.width
        sourceComponent: message.kind === "user" ? userBubble
                       : message.kind === "notice" ? notice
                       : message.kind === "action" ? action
                       : message.kind === "confirm" ? confirmCard
                       : message.kind === "choice" ? choiceCard
                       : assistantText
    }

    component Label: Text {
        color: Theme.text
        font.family: Theme.sans
        font.pixelSize: 13
        lineHeight: 1.3
        wrapMode: Text.Wrap
    }

    component Card: Rectangle {
        default property alias content: column.data
        implicitHeight: column.implicitHeight + 24
        radius: Theme.radiusCard
        color: Theme.card
        border.color: Theme.cardBorder

        ColumnLayout {
            id: column
            x: 12
            y: 12
            width: parent.width - 24
            spacing: 8
        }
    }

    Component {
        id: userBubble
        Item {
            implicitHeight: bubble.implicitHeight
            Rectangle {
                id: bubble
                anchors.right: parent.right
                width: Math.min(parent.width * 0.85, userText.implicitWidth + 24)
                implicitHeight: userText.implicitHeight + 18
                radius: 12
                color: Theme.selected
                border.color: Theme.accent
                Label {
                    id: userText
                    x: 12
                    y: 9
                    width: parent.width - 24
                    text: message.text
                    color: Theme.selectedText
                }
            }
        }
    }

    Component {
        id: assistantText
        Label {
            text: message.text
            textFormat: Text.PlainText
        }
    }

    Component {
        id: notice
        Rectangle {
            implicitHeight: noticeText.implicitHeight + 16
            radius: Theme.radiusControl
            color: Theme.warningBg
            border.color: Theme.warningBorder
            Label {
                id: noticeText
                x: 10
                y: 8
                width: parent.width - 20
                text: message.text
                color: Theme.warningText
            }
        }
    }

    Component {
        id: action
        Rectangle {
            id: actionBox
            readonly property bool failed: message.status === "failed"
            implicitHeight: actionRow.implicitHeight + 14
            radius: Theme.radiusControl
            color: Theme.window
            border.color: Theme.panelBorder
            ColumnLayout {
                id: actionRow
                x: 10
                y: 7
                width: parent.width - 20
                spacing: 2
                RowLayout {
                    spacing: 8
                    Text {
                        text: actionBox.failed ? "✕" : "✓"
                        color: actionBox.failed ? Theme.dangerText : Theme.success
                        font.pixelSize: 13
                        font.weight: Font.Bold
                        Accessible.ignored: true
                    }
                    Label {
                        Layout.fillWidth: true
                        text: message.text
                        color: Theme.textButton
                        font.pixelSize: 12
                    }
                }
                Label {
                    Layout.fillWidth: true
                    visible: message.detail.length > 0
                    text: message.detail
                    color: Theme.dangerText
                    font.pixelSize: 12
                }
            }
        }
    }

    Component {
        id: confirmCard
        Card {
            Text {
                text: message.danger ? qsTr("PARAR") : qsTr("VAI AO AR")
                color: message.danger ? Theme.dangerText : Theme.textSecondary
                font.family: Theme.sans
                font.pixelSize: 11
                font.weight: Font.Bold
                font.letterSpacing: 1.2
            }
            RowLayout {
                Layout.fillWidth: true
                spacing: 8
                Rectangle {
                    Layout.alignment: Qt.AlignTop
                    Layout.topMargin: 5
                    implicitWidth: 8
                    implicitHeight: 8
                    radius: 4
                    color: message.danger ? Theme.dangerText : Theme.program
                }
                Label {
                    Layout.fillWidth: true
                    text: message.text
                }
            }
            RowLayout {
                visible: message.status === "pending"
                spacing: 8
                TButton {
                    implicitHeight: 36
                    text: message.danger ? qsTr("Parar") : qsTr("Executar")
                    fill: message.danger ? Theme.dangerBg : Theme.primary
                    stroke: message.danger ? Theme.dangerBorder : Theme.primary
                    ink: message.danger ? Theme.dangerText : Theme.textOnPrimary
                    onClicked: App.assistant.confirm(message.messageId)
                }
                TButton {
                    implicitHeight: 36
                    text: qsTr("Cancelar")
                    onClicked: App.assistant.cancel(message.messageId)
                }
            }
            Label {
                Layout.fillWidth: true
                visible: message.status !== "pending"
                font.pixelSize: 12
                color: message.status === "done" ? Theme.success
                     : message.status === "failed" ? Theme.dangerText : Theme.textSecondary
                text: message.status === "done" ? qsTr("Executado")
                    : message.status === "failed" ? qsTr("Não deu certo: %1").arg(message.detail)
                    : qsTr("Cancelado")
            }
        }
    }

    Component {
        id: choiceCard
        Card {
            Label {
                Layout.fillWidth: true
                text: message.text
            }
            Repeater {
                model: message.options
                TButton {
                    id: option
                    required property var modelData
                    readonly property bool picked: message.chosen === modelData.value
                    readonly property bool locked: message.status !== "pending"
                    Layout.fillWidth: true
                    implicitHeight: modelData.detail.length > 0 ? 48 : 40
                    alignLeft: true
                    text: modelData.label
                    subtitle: modelData.detail
                    enabled: !locked
                    opacity: locked && !picked ? 0.45 : 1
                    fill: picked ? Theme.selected : Theme.button
                    stroke: picked ? Theme.accent : Theme.fieldBorder
                    ink: picked ? Theme.selectedText : Theme.text
                    onClicked: App.assistant.choose(message.messageId, option.modelData.value)
                }
            }
        }
    }
}

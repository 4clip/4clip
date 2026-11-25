import QtQuick
import QtQuick.Layouts

import FourclipUi

// "Entregas recentes" do webhook escolhido (mockup Webhooks): nome e URL, Editar, Enviar teste
// e Excluir; o aviso de pausa automática; a tabela de entregas e o payload da escolhida.
Rectangle {
    id: card

    required property WebhookController webhooks
    readonly property var hook: webhooks.selected
    signal editRequested(string id)
    signal removeRequested(string id)

    implicitHeight: column.implicitHeight + 32
    radius: Theme.radiusCard
    color: Theme.card
    border.color: Theme.cardBorder
    Accessible.role: Accessible.Grouping
    Accessible.name: qsTr("Entregas recentes")

    ColumnLayout {
        id: column
        x: 16
        y: 16
        width: parent.width - 32
        spacing: 12

        RowLayout {
            Layout.fillWidth: true
            spacing: 10

            ColumnLayout {
                Layout.fillWidth: true
                spacing: 2
                Text {
                    text: qsTr("Entregas recentes").toUpperCase()
                    color: Theme.textSecondary
                    font.family: Theme.sans
                    font.pixelSize: 11
                    font.weight: Font.Bold
                    font.letterSpacing: 1.2
                }
                Text {
                    Layout.fillWidth: true
                    text: qsTr("%1 · %2").arg(card.hook.name || "").arg(card.hook.url || "")
                    color: Theme.text
                    font.family: Theme.sans
                    font.pixelSize: 14
                    font.weight: Font.DemiBold
                    elide: Text.ElideRight
                }
            }
            Text {
                text: qsTr("Guardamos as últimas %1 entregas por %2 dias").arg(card.webhooks.maxDeliveries)
                                                                        .arg(card.webhooks.retentionDays)
                color: Theme.textSecondary
                font.family: Theme.sans
                font.pixelSize: 12
            }
            SmallButton {
                text: qsTr("Editar")
                Accessible.name: qsTr("Editar %1").arg(card.hook.name || "")
                onClicked: card.editRequested(card.hook.id)
            }
            SmallButton {
                text: qsTr("Enviar teste")
                onClicked: card.webhooks.sendTest(card.hook.id)
            }
            SmallButton {
                text: qsTr("Excluir")
                fill: Theme.dangerBg
                stroke: Theme.dangerBorder
                ink: Theme.dangerText
                Accessible.name: qsTr("Excluir %1").arg(card.hook.name || "")
                onClicked: card.removeRequested(card.hook.id)
            }
        }

        WebhookPausedNotice {
            Layout.fillWidth: true
            visible: card.hook.autoPaused === true
            failures: card.webhooks.autoPauseFailures
        }

        RowLayout {
            Layout.fillWidth: true
            spacing: 14

            WebhookDeliveryTable {
                id: table
                Layout.fillWidth: true
                Layout.preferredWidth: 5
                Layout.horizontalStretchFactor: 5
                Layout.alignment: Qt.AlignTop
                visible: card.webhooks.deliveries.count > 0
                webhooks: card.webhooks
                canResend: card.hook.active === true
            }
            WebhookPayloadView {
                Layout.fillWidth: true
                Layout.preferredWidth: 3
                Layout.horizontalStretchFactor: 3
                Layout.alignment: Qt.AlignTop
                visible: card.webhooks.deliveries.count > 0
                line: table.currentLine
            }
            Text {
                Layout.fillWidth: true
                visible: card.webhooks.deliveries.count === 0
                text: qsTr("Nenhuma entrega nos últimos %1 dias. Use “Enviar teste” para conferir o endereço.")
                      .arg(card.webhooks.retentionDays)
                color: Theme.textSecondary
                font.family: Theme.sans
                font.pixelSize: 12
                wrapMode: Text.WordWrap
            }
        }
    }

    component SmallButton: TButton {
        implicitHeight: 32
        leftPadding: 12
        rightPadding: 12
        textSize: 12
        ink: Theme.textButton
    }
}

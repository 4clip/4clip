pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Layouts

import FourclipUi

// "Webhooks cadastrados" (mockup Webhooks): cabeçalho das colunas e uma linha por webhook.
// Clicar numa linha escolhe o webhook das entregas recentes abaixo.
Rectangle {
    id: list

    required property WebhookController webhooks
    // Larguras das colunas fixas (última entrega, status, ativo), como no mockup.
    readonly property int lastWidth: 190
    readonly property int statusWidth: 140
    readonly property int activeWidth: 56

    implicitHeight: column.implicitHeight + 2
    radius: Theme.radiusCard
    color: Theme.card
    border.color: Theme.cardBorder
    clip: true
    Accessible.role: Accessible.List
    Accessible.name: qsTr("Webhooks cadastrados")

    ColumnLayout {
        id: column
        x: 1
        y: 1
        width: parent.width - 2
        spacing: 0

        RowLayout {
            Layout.fillWidth: true
            Layout.preferredHeight: 36
            Layout.leftMargin: 14
            Layout.rightMargin: 14
            spacing: 16

            ColumnTitle { Layout.fillWidth: true; text: qsTr("Webhook e eventos") }
            ColumnTitle { Layout.preferredWidth: list.lastWidth; text: qsTr("Última entrega") }
            ColumnTitle { Layout.preferredWidth: list.statusWidth; text: qsTr("Status") }
            ColumnTitle {
                Layout.preferredWidth: list.activeWidth
                horizontalAlignment: Text.AlignRight
                text: qsTr("Ativo")
            }
        }

        Repeater {
            model: list.webhooks.hooks

            WebhookRow {
                Layout.fillWidth: true
                webhooks: list.webhooks
                lastWidth: list.lastWidth
                statusWidth: list.statusWidth
                activeWidth: list.activeWidth
            }
        }
    }

    component ColumnTitle: Text {
        Layout.minimumWidth: Layout.preferredWidth > 0 ? Layout.preferredWidth : 0
        color: Theme.textSecondary
        font.family: Theme.sans
        font.pixelSize: 11
        font.weight: Font.Bold
        font.letterSpacing: 1.2
        font.capitalization: Font.AllUppercase
        elide: Text.ElideRight
    }
}

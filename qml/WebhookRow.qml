pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

import FourclipUi
import "WebhookFormat.js" as WebhookFormat

// Linha da lista de webhooks: nome, método, URL e eventos; última entrega (código, duração,
// quando); status (ativo, com falhas, pausado) e o interruptor. Clicar escolhe o webhook.
Rectangle {
    id: row

    required property WebhookController webhooks
    required property string webhookId
    required property string name
    required property string method
    required property string url
    required property var events
    required property int lastCode
    required property double lastDurationMs
    required property string lastWhen
    required property string status
    required property bool active
    property int lastWidth: 190
    property int statusWidth: 140
    property int activeWidth: 56

    readonly property bool isSelected: webhooks.selectedId === webhookId
    readonly property color statusInk: status === "active" ? Theme.success
                                     : status === "failing" ? Theme.dangerText : Theme.warningText
    readonly property color statusDot: status === "active" ? Theme.preview
                                     : status === "failing" ? Theme.program : Theme.warning

    implicitHeight: content.implicitHeight + 24
    color: isSelected ? Theme.selected : "transparent"
    border.color: isSelected ? Theme.accent : "transparent"

    Rectangle { anchors.top: parent.top; width: parent.width; height: 1; color: Theme.panelBorder }

    RowLayout {
        id: content
        anchors.fill: parent
        anchors.leftMargin: 14
        anchors.rightMargin: 14
        spacing: 16

        AbstractButton {
            id: pick
            Layout.fillWidth: true
            Layout.fillHeight: true
            focusPolicy: Qt.TabFocus
            checkable: false
            Accessible.role: Accessible.Button
            Accessible.name: qsTr("Ver entregas de %1").arg(row.name)
            onClicked: row.webhooks.selectedId = row.webhookId

            contentItem: WebhookRowSummary {
                name: row.name
                method: row.method
                url: row.url
                events: row.events
                unavailable: row.events.filter(event => row.webhooks.availableEvents.indexOf(event) < 0)
            }
            background: Rectangle {
                color: "transparent"
                radius: 4
                border.width: pick.visualFocus ? 2 : 0
                border.color: Theme.accentText
            }
        }

        ColumnLayout {
            Layout.preferredWidth: row.lastWidth
            Layout.minimumWidth: row.lastWidth
            Layout.maximumWidth: row.lastWidth
            spacing: 4

            Text {
                visible: row.lastCode < 0
                text: qsTr("Nenhuma entrega ainda")
                color: Theme.textSecondary
                font.family: Theme.sans
                font.pixelSize: 12
            }
            RowLayout {
                visible: row.lastCode >= 0
                spacing: 8
                WebhookCodeChip { code: row.lastCode }
                Text {
                    text: WebhookFormat.duration(row.lastDurationMs)
                    color: Theme.textButton
                    font.family: Theme.mono
                    font.pixelSize: 12
                }
            }
            Text {
                visible: row.lastCode >= 0
                text: row.lastWhen
                color: Theme.textSecondary
                font.family: Theme.sans
                font.pixelSize: 12
            }
        }

        RowLayout {
            Layout.preferredWidth: row.statusWidth
            Layout.minimumWidth: row.statusWidth
            Layout.maximumWidth: row.statusWidth
            spacing: 6
            Rectangle { implicitWidth: 8; implicitHeight: 8; radius: 4; color: row.statusDot }
            Text {
                Layout.fillWidth: true
                text: row.status === "active" ? qsTr("Ativo")
                    : row.status === "failing" ? qsTr("Ativo · com falhas") : qsTr("Pausado")
                color: row.statusInk
                font.family: Theme.sans
                font.pixelSize: 12
                font.weight: Font.DemiBold
                elide: Text.ElideRight
            }
        }

        Item {
            Layout.preferredWidth: row.activeWidth
            Layout.minimumWidth: row.activeWidth
            Layout.maximumWidth: row.activeWidth
            implicitHeight: 36
            TSwitch {
                anchors.right: parent.right
                anchors.verticalCenter: parent.verticalCenter
                checked: row.active
                Accessible.name: qsTr("Ativar %1").arg(row.name)
                onToggled: row.webhooks.setActive(row.webhookId, checked)
            }
        }
    }
}

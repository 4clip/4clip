import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

import "WebhookFormat.js" as WebhookFormat

// Linha da tabela de entregas recentes (papéis do WebhookDeliveryModel): evento (clicar mostra
// o payload), horário, código, duração e Reenviar. A WebhookPayloadView lê os outros papéis.
Rectangle {
    id: line

    required property int index
    required property string deliveryKey
    required property string event
    required property string when
    required property int code
    required property double durationMs
    required property string deliveryState
    required property string deliveryId
    required property int attempts
    required property bool timedOut
    required property string headers
    required property string body
    required property string response
    required property string error
    required property bool resendable

    property bool isCurrent: false
    property bool resent: false
    property bool canResend: true // o webhook está ativo
    property int timeWidth: 80
    property int codeWidth: 52
    property int durationWidth: 64
    property int actionWidth: 76
    signal chosen
    signal resendRequested

    readonly property bool finished: deliveryState === "delivered" || deliveryState === "failed"

    implicitHeight: 40
    color: isCurrent ? Theme.selected : "transparent"

    Rectangle { width: parent.width; height: 1; color: Theme.panelBorder }

    RowLayout {
        anchors.fill: parent
        anchors.leftMargin: 12
        anchors.rightMargin: 12
        spacing: 8

        AbstractButton {
            id: pick
            Layout.fillWidth: true
            Layout.fillHeight: true
            focusPolicy: Qt.TabFocus
            Accessible.name: qsTr("Ver payload de %1 às %2").arg(line.event).arg(line.when)
            onClicked: line.chosen()
            contentItem: Text {
                text: line.event
                color: Theme.text
                font.family: Theme.mono
                font.pixelSize: 12
                elide: Text.ElideRight
                verticalAlignment: Text.AlignVCenter
            }
            background: Rectangle {
                color: "transparent"
                radius: 4
                border.width: pick.visualFocus ? 2 : 0
                border.color: Theme.accentText
            }
        }
        MonoText { columnWidth: line.timeWidth; text: line.when }
        Item {
            Layout.preferredWidth: line.codeWidth
            Layout.minimumWidth: line.codeWidth
            implicitHeight: 22
            WebhookCodeChip { visible: line.finished; code: line.code }
            MonoText { visible: !line.finished; text: "…" }
        }
        MonoText {
            columnWidth: line.durationWidth
            text: line.finished ? WebhookFormat.duration(line.durationMs) : ""
        }
        TButton {
            Layout.preferredWidth: line.actionWidth
            Layout.minimumWidth: line.actionWidth
            implicitHeight: 28
            leftPadding: 8
            rightPadding: 8
            textSize: 12
            ink: Theme.textButton
            enabled: line.canResend && line.resendable
            text: line.resent ? qsTr("Reenviado") : qsTr("Reenviar")
            Accessible.name: qsTr("Reenviar %1 das %2").arg(line.event).arg(line.when)
            onClicked: line.resendRequested()
        }
    }

    // Coluna de largura fixa: não encolhe quando o nome do evento é longo.
    component MonoText: Text {
        property int columnWidth: -1
        Layout.preferredWidth: columnWidth
        Layout.minimumWidth: Math.max(0, columnWidth)
        color: Theme.textButton
        font.family: Theme.mono
        font.pixelSize: 12
        elide: Text.ElideRight
    }
}

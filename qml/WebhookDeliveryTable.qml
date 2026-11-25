pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Layouts

import FourclipUi

// Tabela das entregas recentes (mockup Webhooks): evento, horário, código, duração e Reenviar.
// Clicar no evento mostra o payload ao lado. `current` é a linha escolhida (WebhookDeliveryLine).
Rectangle {
    id: table

    required property WebhookController webhooks
    property int current: 0
    // Linha escolhida (com headers, body, response…), para o payload ao lado.
    property Item currentLine: null
    // Chaves reenviadas nesta tela, para o botão virar "Reenviado".
    property var resent: ({})
    // Reenviar depende do webhook ativo (pausado não reenvia).
    property bool canResend: true

    readonly property int timeWidth: 80
    readonly property int codeWidth: 52
    readonly property int durationWidth: 64
    readonly property int actionWidth: 76

    implicitHeight: column.implicitHeight + 2
    radius: Theme.radiusControl
    color: "transparent"
    border.color: Theme.cardBorder
    clip: true

    // Entregas novas entram no topo: a escolha acompanha a mesma entrega.
    Connections {
        target: table.webhooks.deliveries
        function onRowsInserted(parent, first, last) {
            if (first <= table.current)
                table.current += last - first + 1
        }
        function onModelReset() { table.current = 0 }
    }

    function markResent(key) {
        const copy = Object.assign({}, resent)
        copy[key] = true
        resent = copy
    }

    ColumnLayout {
        id: column
        x: 1
        y: 1
        width: parent.width - 2
        spacing: 0

        Rectangle {
            Layout.fillWidth: true
            implicitHeight: 32
            color: Theme.panel
            radius: Theme.radiusControl

            RowLayout {
                anchors.fill: parent
                anchors.leftMargin: 12
                anchors.rightMargin: 12
                spacing: 8
                HeadText { Layout.fillWidth: true; text: qsTr("Evento") }
                HeadText { columnWidth: table.timeWidth; text: qsTr("Horário") }
                HeadText { columnWidth: table.codeWidth; text: qsTr("Status") }
                HeadText { columnWidth: table.durationWidth; text: qsTr("Duração") }
                HeadText { columnWidth: table.actionWidth }
            }
        }

        Repeater {
            model: table.webhooks.deliveries

            WebhookDeliveryLine {
                id: line
                Layout.fillWidth: true
                isCurrent: line.index === table.current
                resent: table.resent[line.deliveryKey] === true
                canResend: table.canResend
                timeWidth: table.timeWidth
                codeWidth: table.codeWidth
                durationWidth: table.durationWidth
                actionWidth: table.actionWidth
                onIsCurrentChanged: if (line.isCurrent) table.currentLine = line
                Component.onCompleted: if (line.isCurrent) table.currentLine = line
                onChosen: table.current = line.index
                onResendRequested: {
                    if (table.webhooks.resend(line.deliveryKey)) {
                        table.markResent(line.deliveryKey)
                        table.current = 0 // o reenvio entra no topo
                    }
                }
            }
        }
    }

    // Título de coluna; com columnWidth, de largura fixa (não encolhe com o nome do evento).
    component HeadText: Text {
        property int columnWidth: -1
        Layout.preferredWidth: columnWidth
        Layout.minimumWidth: Math.max(0, columnWidth)
        color: Theme.textSecondary
        font.family: Theme.sans
        font.pixelSize: 11
        font.weight: Font.Bold
        font.letterSpacing: 0.6
        font.capitalization: Font.AllUppercase
        elide: Text.ElideRight
    }
}

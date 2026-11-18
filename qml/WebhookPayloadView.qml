import QtQuick
import QtQuick.Layouts

import "WebhookFormat.js" as WebhookFormat

// "Payload enviado" da entrega escolhida (mockup Webhooks): id da entrega, Copiar, cabeçalhos
// (segredos mascarados), corpo exato e o resumo da resposta do servidor.
ColumnLayout {
    id: view

    // Linha da WebhookDeliveryTable (papéis do WebhookDeliveryModel); null sem entrega.
    property Item line: null

    readonly property var delivery: line
    readonly property bool failed: delivery !== null && (delivery.deliveryState === "failed" || delivery.deliveryState === "dropped")

    spacing: 8

    // O que o servidor fez na última tentativa. Num 3xx, `error` diz para onde redirecionou.
    function reply(d) {
        const took = WebhookFormat.duration(d.durationMs)
        if (d.timedOut)
            return qsTr("Sem resposta do servidor após %1.").arg(took)
        if (d.code > 0 && d.error !== "")
            return qsTr("Resposta do servidor: %1 em %2. %3.").arg(d.code).arg(took).arg(d.error)
        if (d.code > 0)
            return qsTr("Resposta do servidor: %1 em %2.").arg(d.code).arg(took)
        return qsTr("Não foi possível conectar: %1.").arg(d.error)
    }

    // Resumo da resposta, como no mockup ("Resposta do servidor: 200 em 142 ms.").
    function outcome(d) {
        if (d.deliveryState === "pending")
            return qsTr("Enviando…")
        if (d.deliveryState === "dropped")
            return qsTr("Não enviada: a fila encheu ou o webhook foi pausado antes do envio.")
        if (d.deliveryState === "retrying")
            return qsTr("%1 Tentativa %2; vamos tentar de novo.").arg(reply(d)).arg(d.attempts)
        if (d.deliveryState === "failed" && d.attempts > 1)
            return d.attempts - 1 === 1 ? qsTr("%1 Tentamos mais 1 vez, sem sucesso.").arg(reply(d))
                                       : qsTr("%1 Tentamos mais %2 vezes, sem sucesso.").arg(reply(d)).arg(d.attempts - 1)
        return reply(d)
    }

    RowLayout {
        Layout.fillWidth: true
        spacing: 8

        Text {
            text: qsTr("Payload enviado").toUpperCase()
            color: Theme.textSecondary
            font.family: Theme.sans
            font.pixelSize: 11
            font.weight: Font.Bold
            font.letterSpacing: 1.2
        }
        Text {
            Layout.fillWidth: true
            horizontalAlignment: Text.AlignRight
            elide: Text.ElideLeft
            text: view.delivery ? view.delivery.deliveryId : ""
            color: Theme.textSecondary
            font.family: Theme.mono
            font.pixelSize: 11
        }
        CopyButton {
            implicitHeight: 28
            leftPadding: 10
            rightPadding: 10
            textSize: 12
            ink: Theme.textButton
            enabled: view.delivery !== null
            what: qsTr("payload")
            textToCopy: () => view.delivery ? view.delivery.body : ""
        }
    }

    WebhookCodeView {
        Layout.fillWidth: true
        text: view.delivery ? view.delivery.headers : ""
        ink: Theme.textSecondary
        textSize: 11
        wrapMode: TextEdit.WrapAnywhere
        Accessible.name: qsTr("Cabeçalhos enviados")
    }

    WebhookCodeView {
        Layout.fillWidth: true
        maximumHeight: 230
        text: view.delivery ? view.delivery.body : ""
        Accessible.name: qsTr("Corpo enviado")
    }

    Text {
        Layout.fillWidth: true
        visible: view.delivery !== null
        text: view.delivery ? view.outcome(view.delivery) : ""
        color: view.failed ? Theme.dangerText : view.delivery && view.delivery.deliveryState === "delivered" ? Theme.success
                                                                                                       : Theme.textSecondary
        font.family: Theme.sans
        font.pixelSize: 12
        wrapMode: Text.WordWrap
    }
    Text {
        Layout.fillWidth: true
        visible: view.delivery !== null && view.delivery.response.length > 0
        text: view.delivery ? view.delivery.response : ""
        color: Theme.textTertiary
        font.family: Theme.mono
        font.pixelSize: 11
        maximumLineCount: 3
        elide: Text.ElideRight
        wrapMode: Text.WrapAnywhere
    }
}

pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Layouts

import FourclipUi

// Fila de envio para a nuvem (App.cloudUpload.uploads), na ordem de chegada: enviando com
// progresso, esperando, enviado e falhou com "Tentar de novo". Pausar vale até retomar ou
// até fechar o 4clip.
SettingsCard {
    id: card

    readonly property CloudUploadController cloud: App.cloudUpload
    readonly property CloudSettingsController setup: App.cloudSettings
    readonly property int total: cloud.uploads.count
    // O que falta no destino deste computador: com isso a fila não anda.
    readonly property string problem: setup.destinationProblems[setup.settings.destination] || ""

    title: qsTr("Fila de envio")
    description: card.total === 0 ? qsTr("Nenhum arquivo na fila.")
               : card.total === 1 ? qsTr("1 arquivo na fila.")
                                  : qsTr("%1 arquivos na fila.").arg(card.total)

    RowLayout {
        Layout.fillWidth: true
        spacing: 12

        Text {
            Layout.fillWidth: true
            readonly property bool waiting: card.cloud.status !== "ready" || card.problem.length > 0
            text: card.cloud.status === "disabled" ? qsTr("Envio desligado.")
                : card.problem.length > 0 ? card.problem
                : card.cloud.status === "paused" ? qsTr("Envio pausado.")
                : card.cloud.status === "streaming" ? qsTr("Esperando a transmissão terminar.")
                                                    : qsTr("Envia um arquivo por vez.")
            color: waiting ? Theme.warningText : Theme.textSecondary
            font.family: Theme.sans
            font.pixelSize: 12
            wrapMode: Text.WordWrap
        }
        TButton {
            implicitHeight: 36
            visible: card.cloud.status !== "disabled"
            text: card.cloud.paused ? qsTr("Retomar envio") : qsTr("Pausar envio")
            onClicked: card.cloud.paused ? card.cloud.resume() : card.cloud.pause()
        }
    }

    // As linhas ficam 1 px para dentro, sem pintar por cima da borda; a última arredonda os
    // cantos de baixo junto com a moldura.
    Rectangle {
        Layout.fillWidth: true
        visible: card.total > 0
        implicitHeight: list.implicitHeight + 2 * list.y
        radius: Theme.radiusControl
        color: "transparent"
        border.color: Theme.cardBorder

        ColumnLayout {
            id: list
            x: 1
            y: 1
            width: parent.width - 2 * x
            spacing: 0

            Repeater {
                model: card.cloud.uploads
                CloudQueueRow {
                    id: queueRow
                    Layout.fillWidth: true
                    cloud: card.cloud
                    last: queueRow.index === card.total - 1
                }
            }
        }
    }
}

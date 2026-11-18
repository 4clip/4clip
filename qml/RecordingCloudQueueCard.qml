pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Layouts

import TakeUi

// Fila de envio para a nuvem (App.cloudUpload.uploads), na ordem de chegada: enviando com
// progresso, esperando, enviado e falhou com "Tentar de novo". Pausar vale até retomar ou
// até fechar o Take.
SettingsCard {
    id: card

    readonly property CloudUploadController cloud: App.cloudUpload
    readonly property int total: cloud.uploads.count

    title: qsTr("Fila de envio")
    description: card.total === 0 ? qsTr("Nenhum arquivo na fila.")
               : card.total === 1 ? qsTr("1 arquivo na fila.")
                                  : qsTr("%1 arquivos na fila.").arg(card.total)

    RowLayout {
        Layout.fillWidth: true
        spacing: 12

        Text {
            Layout.fillWidth: true
            text: card.cloud.status === "paused" ? qsTr("Envio pausado.")
                : card.cloud.status === "streaming" ? qsTr("Esperando a transmissão terminar.")
                : card.cloud.status === "disabled" ? qsTr("Envio desligado.")
                                                   : qsTr("Envia um arquivo por vez.")
            color: card.cloud.status === "ready" ? Theme.textSecondary : Theme.warningText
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

    Rectangle {
        Layout.fillWidth: true
        visible: card.total > 0
        implicitHeight: list.implicitHeight
        radius: Theme.radiusControl
        color: "transparent"
        border.color: Theme.cardBorder
        clip: true

        ColumnLayout {
            id: list
            width: parent.width
            spacing: 0

            Repeater {
                model: card.cloud.uploads
                CloudQueueRow {
                    Layout.fillWidth: true
                    cloud: card.cloud
                }
            }
        }
    }
}

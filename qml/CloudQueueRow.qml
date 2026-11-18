import QtQuick
import QtQuick.Layouts

import TakeUi

// Um arquivo da fila de envio: nome, tipo, tamanho, destino, progresso e o estado (esperando,
// enviando, pausado, enviado, falhou). Falhou tem "Tentar de novo"; enviado ao Drive, "Abrir".
Rectangle {
    id: row

    required property CloudUploadController cloud
    required property string jobId
    required property string fileName
    required property string kind
    required property string uploadState
    required property real progress
    required property real sizeBytes
    required property string error
    required property string destination
    required property string link
    required property string place
    required property string presetName
    required property bool waitingRetry
    required property int index

    readonly property bool failed: uploadState === "failed"
    readonly property bool done: uploadState === "uploaded"
    readonly property bool moving: uploadState === "uploading" || uploadState === "paused"

    implicitHeight: content.implicitHeight + 20
    color: index % 2 === 0 ? "transparent" : Qt.alpha(Theme.panel, 0.6)

    function size(bytes) {
        const gigabytes = bytes / 1e9
        return gigabytes >= 1 ? qsTr("%1 GB").arg(Number(gigabytes).toLocaleString(Qt.locale(), "f", 1))
                              : qsTr("%1 MB").arg(Number(bytes / 1e6).toLocaleString(Qt.locale(), "f", 0))
    }

    function details() {
        const kindText = kind === "iso" ? qsTr("ISO") : kind === "replay" ? qsTr("Replay") : qsTr("Program")
        const where = destination === "drive" ? qsTr("Google Drive") : qsTr("S3")
        const text = qsTr("%1 · %2 · %3").arg(kindText).arg(size(sizeBytes)).arg(where)
        return presetName.length > 0 ? qsTr("%1 · %2").arg(text).arg(presetName) : text
    }

    function stateText() {
        if (failed) return qsTr("Falhou")
        if (done) return qsTr("Enviado")
        if (waitingRetry) return qsTr("Tentando de novo em breve")
        if (uploadState === "uploading")
            return qsTr("Enviando %1%").arg(Math.floor(progress * 100))
        if (uploadState === "paused") return qsTr("Pausado em %1%").arg(Math.floor(progress * 100))
        return qsTr("Na fila")
    }

    ColumnLayout {
        id: content
        x: 12
        y: 10
        width: parent.width - 24
        spacing: 6

        RowLayout {
            Layout.fillWidth: true
            spacing: 12

            ColumnLayout {
                Layout.fillWidth: true
                spacing: 2
                Text {
                    Layout.fillWidth: true
                    text: row.fileName
                    color: Theme.text
                    font.family: Theme.mono
                    font.pixelSize: 12
                    font.weight: Font.DemiBold
                    elide: Text.ElideMiddle
                }
                Text {
                    Layout.fillWidth: true
                    text: row.done && row.place.length > 0 ? qsTr("%1 · %2").arg(row.details()).arg(row.place) : row.details()
                    color: Theme.textSecondary
                    font.family: Theme.sans
                    font.pixelSize: 12
                    elide: Text.ElideRight
                }
            }
            Text {
                text: row.stateText()
                color: row.failed ? Theme.dangerText : row.done ? Theme.success
                     : row.waitingRetry ? Theme.warningText : Theme.textButton
                font.family: Theme.sans
                font.pixelSize: 12
                font.weight: Font.DemiBold
            }
            TButton {
                implicitHeight: 36
                visible: row.failed || row.waitingRetry
                textSize: 12
                text: qsTr("Tentar de novo")
                onClicked: row.cloud.retry(row.jobId)
            }
            TButton {
                implicitHeight: 36
                visible: row.done && row.link.length > 0
                textSize: 12
                text: qsTr("Abrir")
                Accessible.name: qsTr("Abrir %1 no Google Drive").arg(row.fileName)
                onClicked: Qt.openUrlExternally(row.link)
            }
            TButton {
                implicitWidth: 36
                implicitHeight: 36
                leftPadding: 0
                rightPadding: 0
                text: "×"
                fill: "transparent"
                stroke: "transparent"
                ink: Theme.textSecondary
                Accessible.name: row.done ? qsTr("Tirar %1 da fila").arg(row.fileName)
                                          : qsTr("Cancelar o envio de %1").arg(row.fileName)
                onClicked: row.cloud.remove(row.jobId)
            }
        }

        CloudProgressBar {
            Layout.fillWidth: true
            visible: row.moving
            value: row.progress
            paused: row.uploadState === "paused"
        }

        Text {
            Layout.fillWidth: true
            visible: row.error.length > 0 && !row.done
            text: row.error
            color: row.failed ? Theme.dangerText : Theme.warningText
            font.family: Theme.sans
            font.pixelSize: 12
            wrapMode: Text.WordWrap
        }
    }
}

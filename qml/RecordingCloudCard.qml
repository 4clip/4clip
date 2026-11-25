import QtQuick
import QtQuick.Layouts

import FourclipUi

// "Enviar para a nuvem" em Configurações › Gravação (sem mockup: segue os cartões vizinhos).
// Liga o envio, escolhe o destino deste computador (S3 e compatíveis ou Google Drive), confere
// a conexão e o destino deste preset. As regras e a fila têm cartões próprios. As opções, o que
// falta em cada destino e o teste vêm de App.cloudSettings; o estado do envio, de App.cloudUpload.
SettingsCard {
    id: card

    readonly property CloudSettingsController cloud: App.cloudSettings
    readonly property CloudUploadController upload: App.cloudUpload
    readonly property var settings: cloud.settings
    readonly property bool enabledHere: settings.enabled === true
    readonly property bool onS3: settings.destination === "s3"
    readonly property string problem: cloud.destinationProblems[settings.destination] || ""

    title: qsTr("Enviar para a nuvem")
    description: qsTr("Cada gravação sobe sozinha para o seu armazenamento na nuvem depois que o arquivo fecha. A cópia no computador continua.")

    function statusText() {
        if (upload.status === "disabled")
            return qsTr("Desligado: as gravações ficam só neste computador.")
        if (problem.length > 0)
            return problem
        if (upload.status === "streaming")
            return qsTr("Esperando a transmissão terminar para enviar.")
        if (upload.status === "paused")
            return qsTr("Envio pausado. Retome na fila de envio.")
        return onS3 ? qsTr("Ligado: envia para o S3 (%1).").arg(settings.s3.bucket)
                    : qsTr("Ligado: envia para a pasta %1 do Google Drive.").arg(settings.drive.folderName)
    }

    TSwitchRow {
        Layout.fillWidth: true
        color: Theme.panel
        title: qsTr("Enviar as gravações para a nuvem")
        info: qsTr("Vale para este computador, não para o preset. O program sobe sempre; ISO e replay só com as opções das regras de envio.")
        status: card.statusText()
        statusIsWarning: card.enabledHere && card.problem.length > 0
        checked: card.enabledHere
        onToggled: on => card.cloud.update({ enabled: on })
    }

    // Desligado, só o interruptor (como o replay): o resto aparece ao ligar.
    FormField {
        Layout.fillWidth: true
        visible: card.enabledHere
        label: qsTr("Destino")

        RowLayout {
            Layout.fillWidth: true
            spacing: 8
            TChoiceButton {
                Layout.fillWidth: true
                Layout.preferredWidth: 1
                text: qsTr("S3 e compatíveis")
                chosen: card.onS3
                onClicked: card.cloud.update({ destination: "s3" })
            }
            TChoiceButton {
                Layout.fillWidth: true
                Layout.preferredWidth: 1
                text: qsTr("Google Drive")
                chosen: !card.onS3
                onClicked: card.cloud.update({ destination: "drive" })
            }
        }
    }

    CloudS3Form {
        Layout.fillWidth: true
        visible: card.enabledHere && card.onS3
        cloud: card.cloud
    }

    CloudDriveForm {
        Layout.fillWidth: true
        visible: card.enabledHere && !card.onS3
        cloud: card.cloud
    }

    CloudConnectionTest {
        Layout.fillWidth: true
        visible: card.enabledHere
        cloud: card.cloud
    }

    CloudPresetDestination {
        Layout.fillWidth: true
        visible: card.enabledHere
        cloud: card.cloud
    }
}

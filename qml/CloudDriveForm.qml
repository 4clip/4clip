import QtQuick
import QtQuick.Layouts

import FourclipUi

// Destino Google Drive: a conta conectada ("Contas conectadas") e a pasta de destino. Sem client
// ID nesta versão do 4clip, a conta aparece desligada e o motivo fica no estado do envio.
ColumnLayout {
    id: form

    required property CloudSettingsController cloud
    readonly property GoogleAccountController google: cloud.google

    spacing: 12

    CloudGoogleAccountRow {
        Layout.fillWidth: true
        google: form.google
    }

    CloudDriveFolderField {
        Layout.fillWidth: true
        visible: form.google.connected
        cloud: form.cloud
    }
}

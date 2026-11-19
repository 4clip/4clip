pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Layouts

// "Tentar de novo a cada" do input Stream (AddNetwork.dc.html): o intervalo entre as tentativas
// de reconectar. Os intervalos vêm do domínio (StreamSource::RetryChoicesSec).
FormField {
    id: field

    property InputDraftState form

    label: qsTr("Tentar de novo a cada")

    RowLayout {
        Layout.fillWidth: true
        spacing: 8

        Repeater {
            model: StreamUrls.retryChoices

            delegate: TChoiceButton {
                required property int modelData

                Layout.fillWidth: true
                text: qsTr("%1 segundos").arg(modelData)
                chosen: field.form.setting("retrySec", StreamUrls.defaultRetrySec) === modelData
                onClicked: field.form.setSetting("retrySec", modelData)
            }
        }
    }
}

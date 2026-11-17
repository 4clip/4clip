pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Layouts

// Qualidade do destino: Alta, Média ou Econômica (perfis em StreamDestination::profile).
FormField {
    id: field

    property string quality
    signal chosen(string quality)

    label: qsTr("Qualidade")
    info: qsTr("Use Média ou Econômica se a internet da igreja for fraca ou se transmitir para mais de um lugar.")

    RowLayout {
        Layout.fillWidth: true
        spacing: 8

        Repeater {
            model: [{ key: "high", label: qsTr("Alta"), spec: qsTr("1080p · 6 Mbps") },
                    { key: "medium", label: qsTr("Média"), spec: qsTr("720p · 3,5 Mbps") },
                    { key: "economy", label: qsTr("Econômica"), spec: qsTr("480p · 1,5 Mbps") }]

            TChoiceButton {
                required property var modelData
                Layout.fillWidth: true
                Layout.preferredWidth: 1
                implicitHeight: 52
                text: modelData.label
                subtitle: modelData.spec
                chosen: modelData.key === field.quality
                onClicked: field.chosen(modelData.key)
            }
        }
    }
}

pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Layouts

// "Como usar" da página de um plugin da loja: passos numerados [{title, text}].
ColumnLayout {
    id: howTo

    property var steps: []

    visible: steps.length > 0
    spacing: 8

    Text {
        text: qsTr("Como usar")
        color: Theme.text
        font.family: Theme.sans
        font.pixelSize: 14
        font.weight: Font.DemiBold
    }

    Repeater {
        model: howTo.steps

        RowLayout {
            id: step
            required property var modelData
            required property int index
            Layout.fillWidth: true
            spacing: 10

            Text {
                Layout.alignment: Qt.AlignTop
                text: "%1".arg(step.index + 1).padStart(2, "0")
                color: Theme.textTertiary
                font.family: Theme.mono
                font.pixelSize: 16
                font.weight: Font.Bold
            }
            ColumnLayout {
                Layout.fillWidth: true
                spacing: 2

                Text {
                    Layout.fillWidth: true
                    text: step.modelData.title
                    color: Theme.text
                    font.family: Theme.sans
                    font.pixelSize: 13
                    font.weight: Font.DemiBold
                    wrapMode: Text.WordWrap
                }
                Text {
                    Layout.fillWidth: true
                    text: step.modelData.text
                    color: Theme.textSecondary
                    font.family: Theme.sans
                    font.pixelSize: 12
                    wrapMode: Text.WordWrap
                }
            }
        }
    }
}

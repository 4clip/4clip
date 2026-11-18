pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Layouts

// Primeira coluna da lista de webhooks: nome com o método, URL em mono e os eventos assinados.
ColumnLayout {
    id: summary

    property string name
    property string method
    property string url
    property var events: []

    spacing: 6

    RowLayout {
        Layout.fillWidth: true
        spacing: 8

        Text {
            Layout.maximumWidth: summary.width - methodChip.width - 8
            text: summary.name
            color: Theme.text
            font.family: Theme.sans
            font.pixelSize: 14
            font.weight: Font.DemiBold
            elide: Text.ElideRight
        }
        Rectangle {
            id: methodChip
            implicitWidth: methodText.implicitWidth + 12
            implicitHeight: 18
            radius: 4
            color: Theme.panelBorder
            Text {
                id: methodText
                anchors.centerIn: parent
                text: summary.method
                color: Theme.textButton
                font.family: Theme.sans
                font.pixelSize: 10
                font.weight: Font.Bold
            }
        }
        Item { Layout.fillWidth: true }
    }

    Text {
        Layout.fillWidth: true
        text: summary.url
        color: Theme.textSecondary
        font.family: Theme.mono
        font.pixelSize: 12
        elide: Text.ElideMiddle
    }

    Flow {
        Layout.fillWidth: true
        spacing: 4

        Repeater {
            model: summary.events

            Rectangle {
                id: eventChip
                required property string modelData
                implicitWidth: eventText.implicitWidth + 14
                implicitHeight: 22
                radius: 5
                color: Theme.button
                border.color: Theme.fieldBorder
                Text {
                    id: eventText
                    anchors.centerIn: parent
                    text: eventChip.modelData
                    color: Theme.textButton
                    font.family: Theme.mono
                    font.pixelSize: 11
                }
            }
        }
    }
}

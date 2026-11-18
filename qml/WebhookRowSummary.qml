pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Layouts

// Primeira coluna da lista de webhooks: nome com o método, URL em mono e os eventos assinados.
// Evento que não sai agora (o plugin que o publica está desativado) fica apagado, com o aviso.
ColumnLayout {
    id: summary

    property string name
    property string method
    property string url
    property var events: []
    property var unavailable: [] // dos `events`, os que nenhum plugin ativo publica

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
                readonly property bool isUnavailable: summary.unavailable.indexOf(modelData) >= 0
                implicitWidth: chipRow.implicitWidth + 14
                implicitHeight: 22
                radius: 5
                color: isUnavailable ? "transparent" : Theme.button
                border.color: Theme.fieldBorder
                Accessible.role: Accessible.StaticText
                Accessible.name: isUnavailable ? qsTr("%1, indisponível: nenhum plugin ativo publica").arg(modelData)
                                               : modelData
                Row {
                    id: chipRow
                    anchors.centerIn: parent
                    spacing: 5
                    Text {
                        text: eventChip.modelData
                        color: eventChip.isUnavailable ? Theme.textTertiary : Theme.textButton
                        font.family: Theme.mono
                        font.pixelSize: 11
                    }
                    Text {
                        visible: eventChip.isUnavailable
                        text: qsTr("indisponível")
                        color: Theme.warningText
                        font.family: Theme.sans
                        font.pixelSize: 11
                    }
                }
            }
        }
    }
}
